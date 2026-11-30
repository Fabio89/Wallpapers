#pragma once
#include <QAbstractListModel>
#include <QPointer>
#include <QScreen>
#include <QSize>

#include "Core/WallpaperApplier.h"

class Backend;
class DailyWallpaperManager;

class MonitorModel final : public QAbstractListModel
{
    Q_OBJECT

public:
    enum class Role
    {
        MonitorId = Qt::UserRole + 1,
        Name,
        Resolution,
        ImageUrl
    };

    explicit MonitorModel(Backend& backend, const DailyWallpaperManager& dailyWallpaperManager, QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent) const override;

    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;

    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE void refresh();

    Q_INVOKABLE QString displayName(int index) const;

private:
    QStringList monitorIds() const;
    void applyWallpaperPreview();
    void setThumbnailUrl(const QString& monitorId, const QUrl& imageUrl);

    struct Monitor
    {
        QString id;
        QString name;
        QSize resolution;
        QUrl imageUrl;
        QPointer<QScreen> screen;
    };

    QList<Monitor> m_monitors;
    Backend& m_backend;
    const DailyWallpaperManager& m_dailyWallpaperManager;
};
