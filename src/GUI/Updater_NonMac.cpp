#include "Updater.h"

class UpdaterPrivate
{
};

Updater::Updater(QObject* parent)
    : QObject(parent)
    , m_private(new UpdaterPrivate)
{
}

Updater::~Updater()
{
    delete m_private;
}

bool Updater::available() const
{
    return false;
}

void Updater::checkForUpdates()
{
}