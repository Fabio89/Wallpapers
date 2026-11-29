#pragma once

#include <QObject>
#include <QString>

class ConfigManager : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QString baseUrl READ baseUrl NOTIFY configChanged)
    Q_PROPERTY(QString apiKey READ apiKey NOTIFY configChanged)
    Q_PROPERTY(QString albumName READ albumName NOTIFY configChanged)
    Q_PROPERTY(bool isComplete READ isComplete NOTIFY configChanged)

public:
    explicit ConfigManager(QObject* parent = nullptr);

    QString baseUrl() const;
    QByteArray apiKey() const;
    QString albumName() const;

    bool isComplete() const;

    Q_INVOKABLE bool saveConfig(const QString& baseUrl, const QString& apiKey, const QString& albumName);

signals:
    void configChanged();

private:
    bool loadConfig();
    static QString configPath();

    QString m_baseUrl;
    QByteArray m_apiKey;
    QString m_albumName;
};
