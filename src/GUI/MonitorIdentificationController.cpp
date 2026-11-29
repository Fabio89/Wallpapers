#include "MonitorIdentificationController.h"

#include "MonitorModel.h"
#include "Core/Logging.h"

#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickWindow>
#include <QScreen>
#include <QUrl>

MonitorIdentificationController::MonitorIdentificationController(const MonitorModel& monitorModel, QQmlEngine* engine, QObject* parent)
    : QObject(parent), m_monitorModel(monitorModel), m_engine(engine)
{
    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, &MonitorIdentificationController::closeOverlays);
}

MonitorIdentificationController::~MonitorIdentificationController()
{
    m_timer.stop();

    for (const auto& window : m_windows)
    {
        if (window)
        {
            delete window.data();
        }
    }
}

void MonitorIdentificationController::identify()
{
    closeOverlays();

    if (!m_engine)
    {
        LOG_WARNING() << "Cannot identify monitors: QML engine is unavailable.";
        return;
    }

    const auto screens = QGuiApplication::screens();

    if (screens.isEmpty())
        return;

    QQmlComponent component(m_engine, QUrl("qrc:/qt/qml/Wallpapers/MonitorIdentify.qml"));

    if (component.isError())
    {
        LOG_WARNING() << "Failed to load monitor identification QML:" << component.errors();
        return;
    }

    for (qsizetype i = 0; i < screens.size(); ++i)
    {
        QScreen* screen = screens[i];

        QObject* object = component.create();

        if (!object)
        {
            LOG_WARNING() << "Failed to create identification window:" << component.errors();
            closeOverlays();
            return;
        }

        auto* window = qobject_cast<QQuickWindow*>(object);

        if (!window)
        {
            LOG_WARNING() << "MonitorIdentify.qml must have a Window root.";
            delete object;
            closeOverlays();
            return;
        }

        window->setScreen(screen);
        window->setProperty("monitorIdentifier", m_monitorModel.displayName(i));

        const QRect geometry = screen->geometry();

        window->setGeometry(geometry);

        LOG_DEBUG() << "Screen:" << screen->name()
         << "geometry:" << screen->geometry()
         << "virtual geometry:" << screen->virtualGeometry()
         << "window screen before show:" << window->screen()->name()
         << "window geometry:" << window->geometry();

        window->showFullScreen();

        LOG_DEBUG() << "Window screen after show:"
         << window->screen()->name()
         << "geometry:" << window->geometry();

        m_windows.append(window);
    }

    m_timer.start(5000);
}

void MonitorIdentificationController::closeOverlays()
{
    m_timer.stop();

    for (const auto& window : m_windows)
    {
        if (window)
        {
            window->close();
            window->deleteLater();
        }
    }

    m_windows.clear();
}
