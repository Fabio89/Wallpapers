#pragma once

#pragma once

#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QList>

class MonitorModel;
class QQmlEngine;
class QQuickWindow;

class MonitorIdentificationController final : public QObject
{
    Q_OBJECT

public:
    explicit MonitorIdentificationController(const MonitorModel& monitorModel, QQmlEngine* engine, QObject* parent = nullptr);

    ~MonitorIdentificationController() override;

    Q_INVOKABLE void identify();

public slots:
    void closeOverlays();

private:
    const MonitorModel& m_monitorModel;
    QPointer<QQmlEngine> m_engine;
    QList<QPointer<QQuickWindow>> m_windows;
    QTimer m_timer;
};
