#include "PersistenceUtils.h"

#include <QDir>
#include <QSaveFile>
#include <QStandardPaths>

#include "Logging.h"

namespace
{
    void saveToFile(const QJsonObject& data, const QString& path)
    {
        QSaveFile file{path};

        if (!file.open(QIODevice::WriteOnly))
            return;

        file.write(QJsonDocument{data}.toJson(QJsonDocument::Indented));

        if (!file.commit())
            LOG_WARNING() << "Failed to save:" << file.errorString();
    }

    QJsonObject loadFromFile(const QString& path)
    {
        QFile file{path};

        if (!file.open(QIODevice::ReadOnly))
            return {};

        QJsonParseError error;
        const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);

        if (error.error != QJsonParseError::NoError || !document.isObject())
        {
            LOG_WARNING() << "Invalid file:" << error.errorString();
            return {};
        }

        return document.object();
    }
}


QString PersistenceUtils::dailyWallpaperFilePath()
{
    const QString directory = QStandardPaths::writableLocation(QStandardPaths::GenericStateLocation) + "/WallpaperService";

    if (QDir().mkpath(directory))
        return directory + "/daily-wallpapers.json";

    LOG_WARNING() << "Couldn't create directory: " << directory;
    return "";
}

void PersistenceUtils::saveDailyWallpapers(const QJsonObject& data)
{
    saveToFile(data, dailyWallpaperFilePath());
}

QJsonObject PersistenceUtils::loadDailyWallpapers()
{
    return loadFromFile(dailyWallpaperFilePath());
}
