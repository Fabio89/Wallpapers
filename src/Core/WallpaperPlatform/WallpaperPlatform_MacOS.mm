#include "WallpaperPlatform.h"

#import <AppKit/NSWorkspace.h>
#import <AppKit/NSScreen.h>

#include "Core/Logging.h"
#include <QDebug>
#include <QFileInfo>
#include <QUrl>

bool WallpaperPlatform::setWallpaper(int screen, const QUrl& imageUrl)
{
    NSArray<NSScreen*>* screens = NSScreen.screens;

    if (screen < 0 || screen >= static_cast<int>(screens.count))
    {
        LOG_WARNING() << "Invalid screen index:" << screen;
        return false;
    }

    NSScreen* targetScreen = screens[static_cast<NSUInteger>(screen)];

    if (!imageUrl.isLocalFile())
    {
        LOG_WARNING() << "Wallpaper URL is not a local file:" << imageUrl;
        return false;
    }

    const QString imagePath = imageUrl.toLocalFile();

    if (!QFileInfo::exists(imagePath))
    {
        LOG_WARNING() << "Wallpaper image does not exist:" << imagePath;
        return false;
    }

    const QByteArray pathBytes = imagePath.toUtf8();
    NSString* path = [NSString stringWithUTF8String:pathBytes.constData()];

    if (path == nil)
    {
        LOG_WARNING() << "Could not convert wallpaper path to NSString";
        return false;
    }

    NSURL* fileUrl = [NSURL fileURLWithPath:path];

    NSError* error = nil;

    [[NSWorkspace sharedWorkspace]
        setDesktopImageURL:fileUrl
        forScreen:targetScreen
        options:@{}
        error:&error];

    if (error != nil)
    {
        LOG_WARNING() << "Failed to set wallpaper:"
                      << QString::fromNSString(error.localizedDescription);
        return false;
    }

    return true;
}
