#include "WallpaperPlatform.h"

#include <QDBusInterface>
#include <QDBusMessage>
#include <QJsonArray>
#include <QJsonDocument>

namespace
{
    void executeScript(const QString& script)
    {
        QDBusInterface plasma{
            "org.kde.plasmashell",
            "/PlasmaShell",
            "org.kde.PlasmaShell",
            QDBusConnection::sessionBus()
        };

        if (!plasma.isValid())
            throw std::runtime_error("Cannot connect to PlasmaShell");

        const QDBusMessage reply = plasma.call("evaluateScript", script);

        if (reply.type() == QDBusMessage::ErrorMessage)
            throw std::runtime_error(reply.errorMessage().toStdString());
    }
}

bool WallpaperPlatform::setWallpaper(int screen, const QUrl& imageUrl)
{
    const QJsonArray array{imageUrl.toString()};
    const QJsonDocument document{array};
    const QByteArray json = document.toJson(QJsonDocument::Compact);
    const QString encodedUrl = QString::fromUtf8(json).sliced(1, json.size() - 2);

    const QString script = QStringLiteral(R"(
        var ds = desktops();
        var found = false;

        for (var i = 0; i < ds.length; i++) {
            var d = ds[i];

            if (d.screen === %1) {
                d.wallpaperPlugin = "org.kde.image";
                d.currentConfigGroup = ["Wallpaper", "org.kde.image", "General"];
                d.writeConfig("Image", %2);
                found = true;
            }
        }

        if (!found)
            print("No desktop found for screen %1");
    )").arg(screen).arg(encodedUrl);

    executeScript(script);
    return true;
}