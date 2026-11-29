#include "ConfigManager.h"

#include <QDir>
#include <QFile>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>

ConfigManager::ConfigManager(QObject* parent)
{
    loadConfig();
}

QString ConfigManager::baseUrl() const
{
    return m_baseUrl;
}

QByteArray ConfigManager::apiKey() const
{
    return m_apiKey;
}

QString ConfigManager::albumName() const
{
    return m_albumName;
}

bool ConfigManager::isComplete() const
{
    return !m_baseUrl.trimmed().isEmpty()
        && !m_apiKey.trimmed().isEmpty()
        && !m_albumName.trimmed().isEmpty();
}

bool ConfigManager::saveConfig(const QString& baseUrl, const QString& apiKey, const QString& albumName)
{
    if (baseUrl.trimmed().isEmpty()
        || apiKey.trimmed().isEmpty()
        || albumName.trimmed().isEmpty())
        return false;

    QJsonObject object;
    object["baseUrl"] = baseUrl.trimmed();
    object["apiKey"] = apiKey.trimmed();
    object["albumName"] = albumName.trimmed();

    QSaveFile file{configPath()};

    if (!file.open(QIODevice::WriteOnly))
        return false;

    file.write(QJsonDocument{object}.toJson(QJsonDocument::Indented));

    if (!file.commit())
        return false;

    m_baseUrl = baseUrl.trimmed();
    m_apiKey = apiKey.trimmed().toUtf8();
    m_albumName = albumName.trimmed();

    emit configChanged();

    return true;
}

bool ConfigManager::loadConfig()
{
    QFile file{configPath()};

    if (!file.open(QIODevice::ReadOnly))
        return false;

    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());

    if (!document.isObject())
        return false;

    const QJsonObject object = document.object();

    m_baseUrl = object["baseUrl"].toString();
    m_apiKey = object["apiKey"].toString().toUtf8();
    m_albumName = object["albumName"].toString();

    emit configChanged();

    return true;
}

QString ConfigManager::configPath()
{
    const QString directory = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation) + "/WallpaperService";

    if (QDir{}.mkpath(directory))
        return directory + "/config.json";

    return "";
}
