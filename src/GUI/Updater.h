#pragma once

#include <QObject>

class UpdaterPrivate;

class Updater : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool available READ available CONSTANT)

public:
    explicit Updater(QObject* parent = nullptr);
    ~Updater() override;

    [[nodiscard]] bool available() const;

    Q_INVOKABLE void checkForUpdates();

private:
    UpdaterPrivate* m_private;
};