#include "Backend.h"

#include <QDir>
#include <QJsonArray>
#include <QJsonObject>
#include <QLoggingCategory>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRandomGenerator>
#include <QSaveFile>
#include <QStandardPaths>

#include "ConfigManager.h"
#include "Logging.h"
#include "PersistenceUtils.h"

namespace Keys
{
    constexpr auto albumName = "albumName";
    constexpr auto baseUrl = "baseUrl";
    constexpr auto apiKey = "apiKey";
}

Backend::Backend(ConfigManager& config, QObject* parent)
    : QObject{parent},
      m_config{config}
{
}

void Backend::initialise()
{
    if (!m_config.isComplete())
    {
        LOG_WARNING() << "Tried to initialize backend with no valid config.";
    }
}

QFuture<QStringList> Backend::fetchImages(int count)
{
    auto promise = std::make_shared<QPromise<QStringList>>();
    promise->start();

    const QFuture<QStringList> future = promise->future();

    const auto fail = [promise](const QString& message)
    {
        promise->setException(std::make_exception_ptr(std::runtime_error(message.toStdString())));
        promise->finish();
    };

    if (m_config.albumName().isEmpty() || count <= 0)
    {
        fail("Invalid album name or image count");
        return future;
    }

    QNetworkRequest request(QUrl(m_config.baseUrl() + "/api/albums"));

    request.setRawHeader("x-api-key", m_config.apiKey());

    QNetworkReply* reply = m_networkManager.get(request);

    connect(reply, &QNetworkReply::finished, this, [this, reply, promise, fail, count]()
    {
        if (reply->error() != QNetworkReply::NoError)
        {
            fail(reply->errorString());
            reply->deleteLater();
            return;
        }

        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(reply->readAll(), &parseError);

        reply->deleteLater();

        if (parseError.error != QJsonParseError::NoError || !document.isArray())
        {
            fail("Invalid album list response");
            return;
        }

        QString albumId;

        for (const QJsonValue& value : document.array())
        {
            if (const QJsonObject album = value.toObject(); album["albumName"].toString() == m_config.albumName())
            {
                albumId = album["id"].toString();
                break;
            }
        }

        if (albumId.isEmpty())
        {
            fail("Album not found: " + m_config.albumName());
            return;
        }

        // Request assets from the selected album.
        QNetworkRequest assetRequest{QUrl{m_config.baseUrl() + "/api/search/metadata"}};

        assetRequest.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

        assetRequest.setRawHeader("x-api-key", m_config.apiKey());

        QJsonObject payload
        {
            {"albumIds", QJsonArray{albumId}},
            {"size", 1000},
            {"page", 1}
        };

        QNetworkReply* assetReply = m_networkManager.post(assetRequest, QJsonDocument{std::move(payload)}.toJson());

        connect(assetReply, &QNetworkReply::finished, this, [this, assetReply, promise, fail, count]()
        {
            if (assetReply->error() != QNetworkReply::NoError)
            {
                fail(assetReply->errorString());
                assetReply->deleteLater();
                return;
            }

            QJsonParseError error;
            const QJsonDocument document = QJsonDocument::fromJson(assetReply->readAll(), &error);

            assetReply->deleteLater();

            if (error.error != QJsonParseError::NoError || !document.isObject())
            {
                fail("Invalid asset response");
                return;
            }

            const QJsonArray items = document.object()["assets"].toObject()["items"].toArray();

            QStringList assetIds;
            assetIds.reserve(items.size());

            for (const QJsonValue& item : items)
            {
                if (const QString id = item.toObject()["id"].toString(); !id.isEmpty())
                    assetIds.append(id);
            }

            if (assetIds.isEmpty())
            {
                fail("Album contains no assets");
                return;
            }

            const qsizetype startIndex = QRandomGenerator::global()->bounded(static_cast<int>(assetIds.size()));

            QStringList selectedIds;
            selectedIds.reserve(count);

            for (qsizetype i = 0; i < count; ++i)
            {
                const qsizetype index = (startIndex + i) % assetIds.size();
                selectedIds.append(assetIds[index]);
            }

            ensureImagesDownloaded(selectedIds, ImageType::Thumbnail).then(
                this, [promise, selectedIds = std::move(selectedIds)](const QFuture<QStringList>& future)
                {
                    try
                    {
                        static_cast<void>(future.result());

                        promise->addResult(selectedIds);
                        promise->finish();
                    }
                    catch (...)
                    {
                        promise->setException(std::current_exception());
                        promise->finish();
                    }
                });
        });
    });

    return future;
}

QFuture<QUrl> Backend::ensureImageDownloaded(const QString& assetId, ImageType type)
{
    const QString cacheDir = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation) + "/WallpaperService" + (type == ImageType::Thumbnail ? "/Thumbnails" : "/Original");

    if (!QDir{}.mkpath(cacheDir))
    {
        return QtFuture::makeExceptionalFuture<QUrl>(
            std::make_exception_ptr(std::runtime_error("Cannot create cache directory")));
    }

    const QString path = cacheDir + "/" + assetId + ".jpg";

    // Already cached.
    if (QFile::exists(path))
    {
        return QtFuture::makeReadyValueFuture(QUrl::fromLocalFile(path));
    }

    const QUrl thumbnailUrl{QString{type == ImageType::Thumbnail ? "%1/api/assets/%2/thumbnail?size=preview" : "%1/api/assets/%2/original"}.arg(m_config.baseUrl(), assetId)};

    QNetworkRequest request{thumbnailUrl};
    request.setRawHeader("x-api-key", m_config.apiKey());

    auto* reply = m_networkManager.get(request);

    auto promise = std::make_shared<QPromise<QUrl>>();
    promise->start();

    auto future = promise->future();

    connect(reply, &QNetworkReply::finished, this,
            [reply, promise, path]()
            {
                const QByteArray imageData = reply->readAll();

                if (reply->error() != QNetworkReply::NoError)
                {
                    promise->setException(
                        std::make_exception_ptr(std::runtime_error(reply->errorString().toStdString())));
                    promise->finish();
                    reply->deleteLater();
                    return;
                }

                reply->deleteLater();

                QSaveFile file{path};

                if (!file.open(QIODevice::WriteOnly))
                {
                    promise->setException(
                        std::make_exception_ptr(std::runtime_error(file.errorString().toStdString())));
                    promise->finish();
                    return;
                }

                if (file.write(imageData) != imageData.size() || !file.commit())
                {
                    promise->setException(
                        std::make_exception_ptr(std::runtime_error(file.errorString().toStdString())));
                    promise->finish();
                    return;
                }

                const QUrl imageUrl = QUrl::fromLocalFile(path);

                promise->addResult(imageUrl);
                promise->finish();
            });

    return future;
}

QFuture<QStringList> Backend::ensureImagesDownloaded(const QStringList& assetIds, ImageType type)
{
    auto promise = std::make_shared<QPromise<QStringList>>();
    promise->start();

    auto future = promise->future();

    if (assetIds.isEmpty())
    {
        promise->addResult({});
        promise->finish();
        return future;
    }

    auto remaining = std::make_shared<int>(assetIds.size());
    auto urls = std::make_shared<QStringList>(assetIds.size());

    for (qsizetype i = 0; i < assetIds.size(); ++i)
    {
        ensureImageDownloaded(assetIds[i], type)
            .then([promise, remaining, urls, i](const QUrl& url)
            {
                (*urls)[i] = url.toString();

                if (--(*remaining) == 0)
                {
                    promise->addResult(*urls);
                    promise->finish();
                }
            })
            .onFailed([promise](const std::exception& exception)
            {
                promise->setException(std::make_exception_ptr(exception));
                promise->finish();
            });
    }

    return future;
}
