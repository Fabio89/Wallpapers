#pragma once

#include <QUrl>

class WallpaperApplier
{
public:
    virtual ~WallpaperApplier() = default;

    virtual QStringList monitorIds() const = 0;
    virtual void applyWallpaper(const QString& monitorId, const QUrl& imageUrl) = 0;
};
