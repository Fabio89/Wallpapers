#include "PersistenceUtils.h"

#include <QDir>
#include <QSaveFile>
#include <QStandardPaths>

#include "Logging.h"

namespace
{
    QString getFilePath(QStandardPaths::StandardLocation type, QString fileName)
    {
        const QString directory = QStandardPaths::writableLocation(type);

        if (QDir().mkpath(directory))
            return directory + '/' + std::move(fileName);

        return "";
    }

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
    return getFilePath(QStandardPaths::StateLocation, "daily-wallpapers.json");
}

void PersistenceUtils::saveDailyWallpapers(const QJsonObject& data)
{
    saveToFile(data, dailyWallpaperFilePath());
}

QJsonObject PersistenceUtils::loadDailyWallpapers()
{
    return loadFromFile(dailyWallpaperFilePath());
}

QString PersistenceUtils::configFilePath()
{
    return getFilePath(QStandardPaths::AppConfigLocation, "daily-wallpapers-config.json");
}

void PersistenceUtils::saveConfig(const QJsonObject& data)
{
    saveToFile(data, configFilePath());
}

QJsonObject PersistenceUtils::loadConfig()
{
    return loadFromFile(configFilePath());
}
