#include "Updater.h"

#import <Sparkle/Sparkle.h>

#include <QThread>

class UpdaterPrivate
{
public:
    __strong SPUStandardUpdaterController* controller = nil;
};

Updater::Updater(QObject* parent)
    : QObject(parent)
    , m_private(new UpdaterPrivate)
{
    Q_ASSERT(QThread::isMainThread());

    m_private->controller =
        [[SPUStandardUpdaterController alloc]
            initWithStartingUpdater:YES
                    updaterDelegate:nil
                 userDriverDelegate:nil];
}

Updater::~Updater()
{
    delete m_private;
}

bool Updater::available() const
{
    return true;
}

void Updater::checkForUpdates()
{
    Q_ASSERT(QThread::isMainThread());

    [m_private->controller checkForUpdates:nil];
}