#pragma once
#include <qdatetime.h>
#include <QFuture>
#include <qtmetamacros.h>

class QQmlEngine;
class MonitorModel;
class Backend;

class DailyWallpaperManager : public QObject
{
    Q_OBJECT
public:
    explicit DailyWallpaperManager(Backend& backend, QObject* parent = nullptr);
    Q_INVOKABLE QFuture<void> loadOrGenerateDailySelection();
    Q_INVOKABLE QFuture<void> applyDailySelection();

    QStringList assignments() const;

signals:
    void dailySelectionChanged();

private:
    QFuture<QJsonObject> ensureDailySelection();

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
    std::optional<State> m_state;

    int m_numImagesToFetch{10};
};
