#pragma once
#include <QAbstractListModel>
#include <QPointer>
#include <QScreen>
#include <QSize>

#include "Core/WallpaperApplier.h"

class MonitorModel final : public QAbstractListModel, public WallpaperApplier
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

    explicit MonitorModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent) const override;

    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;

    QHash<int, QByteArray> roleNames() const override;

    QStringList monitorIds() const override;

    void applyWallpaper(const QString& monitorId, const QUrl& imageUrl) override;

    Q_INVOKABLE void refresh();

    Q_INVOKABLE QString displayName(int index) const;

private:
    struct Monitor
    {
        QString id;
        QString name;
        QSize resolution;
        QUrl imageUrl;
        QPointer<QScreen> screen;
    };

    QList<Monitor> m_monitors;
};
