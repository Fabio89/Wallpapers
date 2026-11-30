#include <QtGui/QGuiApplication>

#include "Core/Backend.h"
#include "Core/ConfigManager.h"
#include "Core/DailyWallpaperManager.h"

int main(int argc, char* argv[])
{
    QGuiApplication app{argc, argv};

    ConfigManager configManager;

    if (!configManager.isComplete())
    {
        qCritical() << "Configuration is incomplete.";
        return 1;
    }

    Backend backend{configManager};
    DailyWallpaperManager dailyWallpaperManager{backend};

    dailyWallpaperManager.loadOrGenerateDailySelection().then(&dailyWallpaperManager, [&dailyWallpaperManager]
    {
        dailyWallpaperManager.applyDailySelection();
        QCoreApplication::quit();
    }).onFailed([](const std::exception& exception)
    {
        qCritical() << "Failed to load daily selection:" << exception.what();
        QCoreApplication::exit(1);
    });

    return app.exec();
}
