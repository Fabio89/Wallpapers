#include <QtGui/QGuiApplication>

#include "Core/Backend.h"
#include "Core/ConfigManager.h"
#include "Core/DailyWallpaperManager.h"
#include "Core/Logging.h"

int main(int argc, char* argv[])
{
    QGuiApplication app{argc, argv};

    qSetMessagePattern("%{time yyyy-MM-dd hh:mm:ss.zzz} [%{type}] %{category}: %{message}");

    LOG_INFO() << "WallpaperService starting";
    LOG_INFO() << "Arguments:" << app.arguments();

    ConfigManager configManager;

    LOG_INFO() << "Checking configuration";

    if (!configManager.isComplete())
    {
        LOG_CRITICAL() << "Configuration is incomplete";
        return 2;
    }

    LOG_INFO() << "Configuration is complete";

    Backend backend{configManager};
    DailyWallpaperManager dailyWallpaperManager{backend};

    LOG_INFO() << "Loading or generating daily selection";

    dailyWallpaperManager.loadOrGenerateDailySelection()
        .then(&dailyWallpaperManager, [&dailyWallpaperManager]
        {
            LOG_INFO() << "Daily selection loaded successfully";
            LOG_INFO() << "Applying daily selection";

            return dailyWallpaperManager.applyDailySelection()
                .then([]
                {
                    LOG_INFO() << "All wallpapers applied successfully";
                    QMetaObject::invokeMethod(qApp, [] { QCoreApplication::quit(); }, Qt::QueuedConnection);
                })
                .onFailed([](const std::exception& exception)
                {
                    LOG_CRITICAL() << "Wallpaper service failed:" << exception.what();
                    QMetaObject::invokeMethod(qApp, [] { QCoreApplication::exit(3); }, Qt::QueuedConnection);
                });
        });

    const int exitCode = app.exec();

    LOG_INFO() << "WallpaperService exiting with code:" << exitCode;

    return exitCode;
}
