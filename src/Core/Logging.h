#pragma once

#include <QLoggingCategory>

Q_DECLARE_LOGGING_CATEGORY(WallpapersLog)

#define LOG_DEBUG() qCDebug(WallpapersLog)
#define LOG_INFO() qCInfo(WallpapersLog)
#define LOG_WARNING() qCWarning(WallpapersLog)
#define LOG_CRITICAL() qCCritical(WallpapersLog)
