#pragma once

#include <QFuture>
#include <QNetworkAccessManager>

class ConfigManager;

enum class ImageType
{
    Original,
    Thumbnail,
};

class Backend : public QObject
{
    Q_OBJECT

public:
    explicit Backend(ConfigManager& config, QObject* parent = nullptr);

    Q_INVOKABLE void initialise();

    QFuture<QStringList> fetchImages(int count);

    QFuture<QUrl> ensureImageDownloaded(const QString& assetId, ImageType type);
    QFuture<QStringList> ensureImagesDownloaded(const QStringList& assetIds, ImageType type);

signals:
    void imagesFetched(const QStringList& assetIds);

private:

    // const QString m_baseUrl{"http://192.168.68.52:2283"};
    // const QByteArray m_apiKey{"mnSZLIqY4sHn2BWYumv5DXoqi8FSIf7DVH3A5hA"};
    // const QString m_albumName{"Wallpapers"};

    ConfigManager& m_config;

    QNetworkAccessManager m_networkManager;
};
