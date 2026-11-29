#include "MonitorModel.h"

#include "Core/Logging.h"

#include <QGuiApplication>

MonitorModel::MonitorModel(QObject* parent) : QAbstractListModel(parent)
{
    connect(qGuiApp, &QGuiApplication::screenAdded, this, &MonitorModel::refresh);
    connect(qGuiApp, &QGuiApplication::screenRemoved, this, &MonitorModel::refresh);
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

void MonitorModel::applyWallpaper(const QString& monitorId, const QUrl& imageUrl)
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
