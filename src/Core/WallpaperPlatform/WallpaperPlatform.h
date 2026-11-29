#pragma once

#include <QUrl>

class WallpaperPlatform
{
public:
    static void setWallpaper(int screen, const QUrl& imageUrl);
};
