#include "DailyWallpaperManager.h"

#include "Backend.h"
#include "Logging.h"
#include "PersistenceUtils.h"
#include "WallpaperPlatform/WallpaperPlatform.h"

#include <QJsonArray>
#include <QtGui/QGuiApplication>

// {
//     "date": "2026-11-02",
//     "assignments": [
//         {
//             "assetId": "immich-asset-id-123"
//         },
//         {
//             "assetId": "immich-asset-id-456"
//         }
//     ]
// }

namespace Keys
{
    constexpr auto date = "date";
    constexpr auto assignments = "assignments";
    constexpr auto monitorId = "monitorId";
    constexpr auto assetId = "assetId";
}

DailyWallpaperManager::DailyWallpaperManager
(
    Backend& backend,
    QObject* parent
)
    : QObject(parent),
    m_backend(backend)
{
}

QFuture<void> DailyWallpaperManager::loadOrGenerateDailySelection()
{
    m_state.reset();

    return ensureDailySelection().then(this, [this](const QFuture<QJsonObject>& future)
    {
        QJsonObject data = future.result();

        auto dateIt = data.find(Keys::date);
        if (dateIt == data.end())
        {
            LOG_WARNING() << "Missing date in " << PersistenceUtils::dailyWallpaperFilePath();
            return;
        }

        const QString savedDate = dateIt->toString();
        QDate selectionDate = QDate::fromString(savedDate, Qt::ISODate);

        auto assignmentsIt = data.find(Keys::assignments);
        if (assignmentsIt == data.end())
        {
            LOG_WARNING() << "Missing assignments in " << PersistenceUtils::dailyWallpaperFilePath();
            return;
        }

        QVector<Assignment> assignments;

        for (const QJsonArray savedAssignments = assignmentsIt->toArray(); QJsonValueConstRef item : savedAssignments)
        {
            const QJsonObject savedAssignment = item.toObject();

            if (auto assetIdIt = savedAssignment.find(Keys::assetId); assetIdIt != savedAssignment.end())
            {
                assignments.push_back({.assetId = assetIdIt->toString()});
            }
        }

        m_state = {.date = std::move(selectionDate), .assignments = std::move(assignments)};

        emit dailySelectionChanged();
    });
}

QFuture<void> DailyWallpaperManager::applyDailySelection()
{
    auto promise = std::make_shared<QPromise<void>>();
    promise->start();

    QFuture<void> future = promise->future();

    const QList<QScreen*> screens = QGuiApplication::screens();

    if (screens.isEmpty())
    {
        LOG_WARNING() << "No screens detected. Is the service running in a graphical session?";
        promise->finish();
        return future;
    }

    if (!m_state)
    {
        LOG_WARNING() << "No daily wallpaper selection available.";
        promise->finish();
        return future;
    }

    auto remaining = std::make_shared<std::atomic<qsizetype>>(0);
    auto mutex = std::make_shared<std::mutex>();
    auto completed = std::make_shared<bool>(false);

    for (qsizetype i = 0; i < screens.count(); ++i)
    {
        if (i >= m_state->assignments.count())
        {
            LOG_WARNING() << "No assignment found for screen #" << i;
            break;
        }

        ++(*remaining);
    }

    if (*remaining == 0)
    {
        promise->finish();
        return future;
    }

    auto onCompleted = [promise, remaining, mutex, completed]
    {
        std::lock_guard lock(*mutex);

        if (*completed)
            return;

        if (--(*remaining) == 0)
        {
            *completed = true;
            promise->finish();
        }
    };

    auto onFailed = [promise, mutex, completed](const std::exception& exception)
    {
        std::lock_guard lock(*mutex);

        if (*completed)
            return;

        *completed = true;

        promise->setException(std::make_exception_ptr(std::runtime_error(exception.what())));
        promise->finish();
    };

    LOG_INFO() << "Detected screens:" << screens.size();
    LOG_INFO() << "Available assignments:" << m_state->assignments.size();

    for (qsizetype i = 0; i < screens.size(); ++i)
    {
        const int assignmentIndex = i % m_state->assignments.count();
        const QString assetId = m_state->assignments[assignmentIndex].assetId;

        m_backend.ensureImageDownloaded(assetId, ImageType::Original)
            .then(qApp, [i](const QUrl& url)
            {
                LOG_INFO() << "Applying wallpaper to screen #" << i;

                if (!WallpaperPlatform::setWallpaper(i, url))
                    throw std::runtime_error("Failed to apply wallpaper to screen");
            })
            .then(onCompleted)
            .onFailed(onFailed);
    }

    return future;
}

QStringList DailyWallpaperManager::assignments() const
{
    QStringList list;
    if (m_state)
    {
        list.reserve(m_state->assignments.size());
        for (const Assignment& assignment : m_state->assignments)
            list.push_back(assignment.assetId);
    }
    return list;
}

QFuture<QJsonObject> DailyWallpaperManager::ensureDailySelection()
{
    auto promise = std::make_shared<QPromise<QJsonObject>>();
    promise->start();

    QJsonObject data = PersistenceUtils::loadDailyWallpapers();
    auto dateIt = data.find(Keys::date);
    auto assignmentsIt = data.find(Keys::assignments);

    if (dateIt != data.end() && assignmentsIt != data.end())
    {
        const QString savedDate = dateIt->toString();
        QDate selectionDate = QDate::fromString(savedDate, Qt::ISODate);

        if (selectionDate == QDate::currentDate())
        {
            QStringList assetIds;

            for (const QJsonValue& assignment : assignmentsIt->toArray())
            {
                assetIds.push_back(assignment.toObject().value(Keys::assetId).toString());
            }

            return m_backend.ensureImagesDownloaded(assetIds, ImageType::Thumbnail).then([data](const QStringList&)
            {
                return data;
            });
        }
    }

    m_backend.fetchImages(m_numImagesToFetch).then(this, [promise](const QFuture<QStringList>& future)
    {
        try
        {
            const QStringList assetIds = future.result();
            QJsonArray assignments;

            for (const QString& assetId : assetIds)
            {
                assignments.push_back(QJsonObject{{Keys::assetId, assetId}});
            }

            const QJsonObject newData
            {
                {Keys::date, QDate::currentDate().toString(Qt::ISODate)},
                {Keys::assignments, std::move(assignments)}
            };

            PersistenceUtils::saveDailyWallpapers(newData);

            promise->addResult(newData);
            promise->finish();
        }
        catch (const std::exception& e)
        {
            LOG_WARNING() << "Wallpaper selection failed:" << e.what();
            promise->setException(std::current_exception());
        }
    });

    return promise->future();
}
