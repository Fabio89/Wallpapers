#pragma once

#include <QObject>

class WallpaperServiceManager : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool installed READ installed NOTIFY statusChanged)
    Q_PROPERTY(bool running READ running NOTIFY statusChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY statusChanged)

public:
    explicit WallpaperServiceManager(QObject* parent = nullptr);

    bool installed() const;
    bool running() const;
    bool busy() const;

    Q_INVOKABLE void install();
    Q_INVOKABLE void uninstall();
    Q_INVOKABLE void runNow();

signals:
    void statusChanged();

private:
    void operationFailed(const QString& error);

    bool m_installed = false;
    bool m_running = false;
    bool m_busy = false;
};
