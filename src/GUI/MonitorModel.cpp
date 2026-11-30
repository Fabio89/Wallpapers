#include "MonitorModel.h"

#include "Core/DailyWallpaperManager.h"
#include "Core/Logging.h"

#include <QGuiApplication>

#include "Core/Backend.h"

MonitorModel::MonitorModel
(
    Backend& backend,
    const DailyWallpaperManager& dailyWallpaperManager,
    QObject* parent
) :
    QAbstractListModel(parent),
    m_backend(backend),
    m_dailyWallpaperManager(dailyWallpaperManager)
{
    connect(qGuiApp, &QGuiApplication::screenAdded, this, &MonitorModel::refresh);
    connect(qGuiApp, &QGuiApplication::screenRemoved, this, &MonitorModel::refresh);
    connect(&dailyWallpaperManager, &DailyWallpaperManager::dailySelectionChanged, this, &MonitorModel::applyWallpaperPreview);
    refresh();
}

int MonitorModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : m_monitors.size();
}

QVariant MonitorModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_monitors.size())
        return {};

    const Monitor& monitor = m_monitors.at(index.row());

    switch (static_cast<Role>(role))
    {
    case Role::MonitorId:
        return monitor.id;
    case Role::Name:
        return monitor.name;
    case Role::Resolution:
        return monitor.resolution;
    case Role::ImageUrl:
        return monitor.imageUrl;
    default:
        return {};
    }
}

QHash<int, QByteArray> MonitorModel::roleNames() const
{
    return {
        {static_cast<int>(Role::MonitorId), "monitorId"},
        {static_cast<int>(Role::Name), "name"},
        {static_cast<int>(Role::Resolution), "resolution"},
        {static_cast<int>(Role::ImageUrl), "imageUrl"}
    };
}

void MonitorModel::refresh()
{
    const QList<QScreen*> screens = QGuiApplication::screens();

    QList<Monitor> updated;
    updated.reserve(screens.size());

    for (QScreen* screen : screens)
    {
        Monitor monitor
        {
            .id = screen->name(),
            .name = screen->model().isEmpty()
                        ? screen->name()
                        : QString{"%1 %2 (%3)"}.arg(screen->manufacturer(), screen->model(), screen->name()),
            .resolution = screen->size(),
            .imageUrl = QUrl{},
            .screen = screen
        };

        const auto previous = std::ranges::find(m_monitors, monitor.id, &Monitor::id);

        if (previous != m_monitors.end())
        {
            monitor.imageUrl = previous->imageUrl;
        }

        updated.append(std::move(monitor));
    }

    beginResetModel();
    m_monitors = std::move(updated);
    endResetModel();
}

QString MonitorModel::displayName(int index) const
{
    if (index < 0 || index >= m_monitors.size())
        return {};

    return m_monitors[index].name;
}

QStringList MonitorModel::monitorIds() const
{
    QStringList list;
    list.reserve(m_monitors.size());

    for (const Monitor& monitor : m_monitors)
    {
        list.push_back(monitor.id);
    }

    return list;
}

void MonitorModel::applyWallpaperPreview()
{
    const QStringList& assignments = m_dailyWallpaperManager.assignments();

    if (assignments.isEmpty())
    {
        LOG_WARNING() << "No daily wallpaper selection available.";
        return;
    }

    const QStringList ids = monitorIds();

    for (qsizetype i = 0; i < ids.count(); ++i)
    {
        if (assignments.count() <= i)
        {
            LOG_WARNING() << "No assignment found for monitor #" << i;
            break;
        }

        const QString monitorId = ids[i];
        const QString assetId = assignments[i];

        m_backend.ensureImageDownloaded(assetId, ImageType::Thumbnail).then(this, [this, monitorId](const QUrl& url)
        {
            setThumbnailUrl(monitorId, url);
        });
    }
}

void MonitorModel::setThumbnailUrl(const QString& monitorId, const QUrl& imageUrl)
{
    auto it = std::ranges::find_if(m_monitors, [monitorId](const Monitor& monitor) { return monitor.id == monitorId; });
    if (it != m_monitors.end())
    {
        it->imageUrl = imageUrl;

        const int row = static_cast<int>(std::distance(m_monitors.begin(), it));
        emit dataChanged(index(row), index(row), {static_cast<int>(Role::ImageUrl)});
    }
    else
    {
        LOG_WARNING() << "Tried to assign wallpaper to monitor id `" << monitorId << "` which doesn't exist";
    }
}
