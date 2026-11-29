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
    Q_PROPERTY(QString selectedMonitor READ selectedMonitor NOTIFY selectedMonitorChanged)
    Q_PROPERTY(bool connected READ connected NOTIFY connectedStatusChanged)

public:
    explicit Backend(ConfigManager& config, QObject* parent = nullptr);

    Q_INVOKABLE void initialise();

    QFuture<QStringList> fetchImages(int count);

    [[nodiscard]]
    bool connected() const { return m_connected; }

    [[nodiscard]]
    const QString& selectedMonitor() const { return m_selectedMonitorName; }

    QFuture<QUrl> ensureImageDownloaded(const QString& assetId, ImageType type);
    QFuture<QStringList> ensureImagesDownloaded(const QStringList& assetIds, ImageType type);

signals:
    void imageUrlChanged();
    void connectedStatusChanged();
    void selectedMonitorChanged();
    void imagesFetched(const QStringList& assetIds);

private:

    // const QString m_baseUrl{"http://192.168.68.52:2283"};
    // const QByteArray m_apiKey{"mnSZLIqY4sHn2BWYumv5DXoqi8FSIf7DVH3A5hA"};
    // const QString m_albumName{"Wallpapers"};

    ConfigManager& m_config;

    QNetworkAccessManager m_networkManager;
    QString m_selectedMonitorName;
    bool m_connected{};
};
