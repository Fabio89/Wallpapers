#pragma once

#include <QUrl>

class WallpaperPlatform
{
public:
    static bool setWallpaper(int screen, const QUrl& imageUrl);
};
