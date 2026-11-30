#include "MonitorIdentificationController.h"
#include "MonitorModel.h"
#include "Updater.h"
#include "Core/Backend.h"
#include "Core/ConfigManager.h"
#include "Core/DailyWallpaperManager.h"

#include <QGuiApplication>
#include <QLoggingCategory>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "WallpaperServiceManager.h"

int main(int argc, char* argv[])
{
    const QGuiApplication app{argc, argv};

    Updater appUpdater;
    WallpaperServiceManager wallpaperServiceManager;
    ConfigManager configManager;
    Backend backend{configManager};
    DailyWallpaperManager wallpaperManager{backend};
    MonitorModel monitorModel{backend, wallpaperManager};
    QQmlApplicationEngine engine;
    MonitorIdentificationController identificationController{monitorModel, &engine};

    engine.rootContext()->setContextProperty("appUpdater", &appUpdater);
    engine.rootContext()->setContextProperty("wallpaperServiceManager", &wallpaperServiceManager);
    engine.rootContext()->setContextProperty("configManager", &configManager);
    engine.rootContext()->setContextProperty("backend", &backend);
    engine.rootContext()->setContextProperty("monitorModel", &monitorModel);
    engine.rootContext()->setContextProperty("identificationController", &identificationController);
    engine.rootContext()->setContextProperty("wallpaperManager", &wallpaperManager);

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection
    );

    engine.loadFromModule("Wallpapers", "Main");

    return QGuiApplication::exec();
}
