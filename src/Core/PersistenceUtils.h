#pragma once

#include <QJsonObject>

namespace PersistenceUtils
{
    QString dailyWallpaperFilePath();
    void saveDailyWallpapers(const QJsonObject& data);
    QJsonObject loadDailyWallpapers();
}