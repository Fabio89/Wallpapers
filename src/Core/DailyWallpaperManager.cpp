#include "DailyWallpaperManager.h"

#include "Backend.h"
#include "Logging.h"
#include "PersistenceUtils.h"
#include "WallpaperApplier.h"
#include "WallpaperPlatform/WallpaperPlatform.h"

#include <QJsonArray>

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
    WallpaperApplier& wallpaperApplier,
    QObject* parent
)
    : QObject(parent),
      m_backend(backend),
      m_wallpaperApplier(wallpaperApplier)
{
}

void DailyWallpaperManager::loadOrGenerateDailySelection()
{
    m_state.reset();

    ensureDailySelection().then(this, [this](const QFuture<QJsonObject>& future)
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

        applyWallpaperPreview();
    });
}

void DailyWallpaperManager::applyDailySelection()
{
    const QStringList monitorIds = m_wallpaperApplier.monitorIds();
    for (int i = 0; i < monitorIds.count(); ++i)
    {
        m_backend.ensureImageDownloaded(m_state->assignments[i].assetId, ImageType::Original).then([i](const QUrl& url)
        {
            WallpaperPlatform::setWallpaper(i, url);
        });
    }
}

QFuture<QJsonObject> DailyWallpaperManager::ensureDailySelection()
{
    auto promise = std::make_shared<QPromise<QJsonObject>>();
    promise->start();

    const QStringList monitorIds = m_wallpaperApplier.monitorIds();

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

void DailyWallpaperManager::applyWallpaperPreview()
{
    const QStringList monitorIds = m_wallpaperApplier.monitorIds();

    if (!m_state)
    {
        LOG_WARNING() << "Tried to apply wallpapers but no state was found.";
        return;
    }

    for (int i = 0; i < monitorIds.count(); ++i)
    {
        if (m_state->assignments.count() <= i)
        {
            LOG_WARNING() << "No assignment found for monitor #" << i;
            break;
        }

        QString monitorId = monitorIds[i];
        QString assetId = m_state->assignments[i].assetId;

        m_backend.ensureImageDownloaded(assetId, ImageType::Thumbnail).then([this, monitorId](const QUrl& url)
        {
            m_wallpaperApplier.applyWallpaper(monitorId, url);
        });
    }
}
