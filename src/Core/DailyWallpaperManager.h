#pragma once
#include <qdatetime.h>
#include <QFuture>
#include <qtmetamacros.h>

class WallpaperApplier;
class QQmlEngine;
class MonitorModel;
class Backend;

class DailyWallpaperManager : public QObject
{
    Q_OBJECT
public:
    DailyWallpaperManager(Backend& backend, WallpaperApplier& wallpaperApplier, QObject* parent);
    Q_INVOKABLE void loadOrGenerateDailySelection();
    Q_INVOKABLE void applyDailySelection();

private:
    QFuture<QJsonObject> ensureDailySelection();
    void applyWallpaperPreview();

    struct Assignment
    {
        QString assetId;
    };

    struct State
    {
        QDate date;
        QVector<Assignment> assignments;
    };

    Backend& m_backend;
    WallpaperApplier& m_wallpaperApplier;
    std::optional<State> m_state;

    int m_numImagesToFetch{10};
};
