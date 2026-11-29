#include "WallpaperServiceManager.h"

WallpaperServiceManager::WallpaperServiceManager(QObject* parent)
{
}

bool WallpaperServiceManager::installed() const
{
    return false;
}

bool WallpaperServiceManager::running() const
{
    return false;
}

bool WallpaperServiceManager::busy() const
{
    return false;
}

void WallpaperServiceManager::install()
{
}

void WallpaperServiceManager::uninstall()
{
}

void WallpaperServiceManager::runNow()
{
}

void WallpaperServiceManager::operationFailed(const QString& error)
{
}
