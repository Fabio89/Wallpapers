#pragma once

#include <QJsonObject>

namespace PersistenceUtils
{
    QString dailyWallpaperFilePath();
    void saveDailyWallpapers(const QJsonObject& data);
    QJsonObject loadDailyWallpapers();

    QString configFilePath();
    void saveConfig(const QJsonObject& data);
    QJsonObject loadConfig();
}