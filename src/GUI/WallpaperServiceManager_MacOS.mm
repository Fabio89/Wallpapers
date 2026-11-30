
#include "WallpaperServiceManager.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QSaveFile>
#include <QXmlStreamWriter>

#include <unistd.h>

namespace
{
    constexpr auto ServiceLabel = "com.fabio89.wallpapers";

    QString launchAgentDirectory()
    {
        return QDir::homePath() + "/Library/LaunchAgents";
    }

    QString launchAgentPath()
    {
        return launchAgentDirectory() + "/" + ServiceLabel + ".plist";
    }

    QString logDirectory()
    {
        return QDir::homePath() + "/Library/Logs/Wallpapers";
    }

    QString servicePath()
    {
        return QFileInfo(QCoreApplication::applicationDirPath()  + "/../Helpers/WallpaperService").absoluteFilePath();
    }

    QString launchDomain()
    {
        return QStringLiteral("gui/%1").arg(getuid());
    }

    QString serviceTarget()
    {
        return launchDomain() + "/" + ServiceLabel;
    }

    bool runLaunchctl(const QStringList& arguments, QString* error = nullptr)
    {
        QProcess process;
        process.start("/bin/launchctl", arguments);

        if (!process.waitForStarted() || !process.waitForFinished(10000))
        {
            if (error)
                *error = process.errorString();

            process.kill();
            process.waitForFinished();
            return false;
        }

        if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0)
        {
            if (error)
            {
                *error = QString::fromUtf8(process.readAllStandardError());
                if (error->isEmpty())
                    *error = QStringLiteral("launchctl failed.");
            }

            return false;
        }

        return true;
    }

    bool isServiceLoaded()
    {
        return runLaunchctl({"print", serviceTarget()});
    }

    bool writeLaunchAgent(QString* error)
    {
        const QString executable = servicePath();

        if (!QFileInfo::exists(executable))
        {
            *error = QStringLiteral("WallpaperService executable was not found: %1").arg(executable);
            return false;
        }

        if (!QDir().mkpath(launchAgentDirectory())
            || !QDir().mkpath(logDirectory()))
        {
            *error = QStringLiteral("Could not create the LaunchAgent or log directory.");
            return false;
        }

        QSaveFile file(launchAgentPath());

        if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        {
            *error = file.errorString();
            return false;
        }

        QXmlStreamWriter xml(&file);
        xml.setAutoFormatting(true);

        xml.writeStartDocument();
        xml.writeDTD(
            "<!DOCTYPE plist PUBLIC "
            "\"-//Apple//DTD PLIST 1.0//EN\" "
            "\"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">"
        );

        xml.writeStartElement("plist");
        xml.writeAttribute("version", "1.0");

        xml.writeStartElement("dict");

        auto writeKey = [&xml](const QString& key)
        {
            xml.writeTextElement("key", key);
        };

        writeKey("Label");
        xml.writeTextElement("string", ServiceLabel);

        writeKey("ProgramArguments");
        xml.writeStartElement("array");
        xml.writeTextElement("string", executable);
        xml.writeTextElement("string", "--run-once");
        xml.writeEndElement();

        writeKey("StartCalendarInterval");
        xml.writeStartElement("dict");
        writeKey("Hour");
        xml.writeTextElement("integer", "9");
        writeKey("Minute");
        xml.writeTextElement("integer", "0");
        xml.writeEndElement();

        writeKey("StandardOutPath");
        xml.writeTextElement("string", logDirectory() + "/service.log"
        );

        writeKey("StandardErrorPath");
        xml.writeTextElement("string", logDirectory() + "/service-error.log"
        );

        xml.writeEndElement();
        xml.writeEndElement();
        xml.writeEndDocument();

        if (!file.commit())
        {
            *error = file.errorString();
            return false;
        }

        return true;
    }
}

WallpaperServiceManager::WallpaperServiceManager(QObject* parent)
    : QObject(parent)
{
}

bool WallpaperServiceManager::installed() const
{
    return QFileInfo::exists(launchAgentPath()) && QFileInfo::exists(servicePath());
}

bool WallpaperServiceManager::running() const
{
    return installed() && isServiceLoaded();
}

bool WallpaperServiceManager::busy() const
{
    return m_busy;
}

void WallpaperServiceManager::install()
{
    if (m_busy)
        return;

    m_busy = true;
    emit statusChanged();

    QString error;

    // Remove an existing registration before replacing its plist.
    if (isServiceLoaded())
    {
        if (!runLaunchctl({"bootout", serviceTarget()}, &error))
        {
            m_busy = false;
            emit statusChanged();
            emit operationFailed(error);
            return;
        }
    }

    if (!writeLaunchAgent(&error) || !runLaunchctl({"bootstrap", launchDomain(), launchAgentPath()}, &error))
    {
        m_busy = false;
        emit statusChanged();
        emit operationFailed(error);
        return;
    }

    m_busy = false;
    emit statusChanged();
}

void WallpaperServiceManager::uninstall()
{
    if (m_busy)
        return;

    m_busy = true;
    emit statusChanged();

    QString error;

    if (isServiceLoaded() && !runLaunchctl({"bootout", serviceTarget()}, &error))
    {
        m_busy = false;
        emit statusChanged();
        emit operationFailed(error);
        return;
    }

    if (QFileInfo::exists(launchAgentPath()) && !QFile::remove(launchAgentPath()))
    {
        m_busy = false;
        emit statusChanged();
        emit operationFailed(QStringLiteral("Could not remove the LaunchAgent plist."));
        return;
    }

    m_busy = false;
    emit statusChanged();
}

void WallpaperServiceManager::runNow()
{
    if (m_busy)
        return;

    const QString executable = servicePath();

    if (!QFileInfo::exists(executable))
    {
        emit operationFailed(QStringLiteral("WallpaperService executable was not found."));
        return;
    }

    if (running())
    {
        QString error;

        if (!runLaunchctl({"kickstart", "-k", serviceTarget()}, &error))
        {
            emit operationFailed(error);
        }
    }
    else if (!QProcess::startDetached(executable, {"--run-once"}))
    {
        emit operationFailed(QStringLiteral("Could not start WallpaperService."));
    }
}
