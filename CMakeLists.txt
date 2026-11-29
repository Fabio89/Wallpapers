cmake_minimum_required(VERSION 4.3)

project(Wallpapers LANGUAGES CXX)

if (APPLE)
    enable_language(OBJCXX)
    set(CMAKE_OBJCXX_STANDARD 23)
    set(CMAKE_OBJCXX_STANDARD_REQUIRED ON)
    set(CMAKE_OBJCXX_EXTENSIONS OFF)
endif ()

set(CMAKE_CXX_STANDARD 26)

find_package(Qt6 REQUIRED COMPONENTS Quick Qml Network)

qt_policy(SET QTP0001 NEW)
qt_policy(SET QTP0004 NEW)

qt_standard_project_setup()

add_library(WallpapersCore STATIC
        src/Core/Backend.cpp
        src/Core/Backend.h
        src/Core/ConfigManager.cpp
        src/Core/ConfigManager.h
        src/Core/DailyWallpaperManager.cpp
        src/Core/DailyWallpaperManager.h
        src/Core/Logging.cpp
        src/Core/Logging.h
        src/Core/PersistenceUtils.cpp
        src/Core/PersistenceUtils.h
        src/Core/WallpaperPlatform/WallpaperPlatform.h
        src/GUI/WallpaperServiceManager.cpp
        src/GUI/WallpaperServiceManager.h
        src/Core/WallpaperApplier.h
)

if (APPLE)
    target_sources(WallpapersCore PRIVATE
            src/Core/WallpaperPlatform/WallpaperPlatform_MacOS.mm
    )

    set_source_files_properties(
            src/Core/WallpaperPlatform/WallpaperPlatform_MacOS.mm
            PROPERTIES COMPILE_OPTIONS "-Wno-enum-enum-conversion"
    )

    target_link_libraries(WallpapersCore PRIVATE
            "-framework AppKit"
    )

elseif (CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_sources(WallpapersCore PRIVATE
            src/Core/WallpaperPlatform/WallpaperPlatform_Linux.cpp
    )

    find_package(Qt6 REQUIRED COMPONENTS DBus)
    target_link_libraries(WallpapersCore PRIVATE Qt6::DBus)
endif ()

target_link_libraries(WallpapersCore
        PUBLIC
        Qt6::Core
        Qt6::Network
)

target_include_directories(WallpapersCore
        PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

qt_add_executable(WallpapersApp
        src/GUI/main.cpp
        src/GUI/MonitorIdentificationController.cpp
        src/GUI/MonitorIdentificationController.h
        src/GUI/MonitorModel.cpp
        src/GUI/MonitorModel.h
)

qt_add_qml_module(WallpapersApp
        URI Wallpapers
        VERSION 1.0
        QML_FILES
        qml/ConfigSetup.qml
        qml/Main.qml
        qml/MainView.qml
        qml/MonitorCard.qml
        qml/MonitorIdentify.qml
        qml/components/ServiceCard.qml
)

target_link_libraries(WallpapersApp
        PRIVATE
        WallpapersCore
        Qt6::Quick
        Qt6::Qml
        Qt6::Network
)

if (APPLE)
    set_target_properties(WallpapersApp PROPERTIES
            MACOSX_BUNDLE TRUE
            MACOSX_BUNDLE_GUI_IDENTIFIER "com.fabio89.wallpapers"
            MACOSX_BUNDLE_SHORT_VERSION_STRING "1.0.0"
            MACOSX_BUNDLE_BUNDLE_VERSION "1.0.0"
    )
endif ()

qt_add_executable(WallpaperService
        src/Service/main.cpp
)

target_link_libraries(WallpaperService
        PRIVATE
        WallpapersCore
        Qt6::Core
)

if (APPLE)
    add_dependencies(WallpapersApp WallpaperService)

    add_custom_command(TARGET WallpapersApp POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_BUNDLE_DIR:WallpapersApp>/Contents/Helpers"

            COMMAND ${CMAKE_COMMAND} -E copy
            "$<TARGET_FILE:WallpaperService>"
            "$<TARGET_BUNDLE_DIR:WallpapersApp>/Contents/Helpers/WallpaperService"

            COMMENT "Embedding WallpaperService into WallpapersApp bundle"
    )
endif ()