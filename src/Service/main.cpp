#include <QCoreApplication>
#include <QDebug>

#include "Core/ConfigManager.h"

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);

    ConfigManager configManager;

    if (!configManager.isComplete()) {
        qCritical() << "Configuration is incomplete.";
        return 1;
    }

    qInfo() << "WallpaperService started successfully.";

    return 0;
}