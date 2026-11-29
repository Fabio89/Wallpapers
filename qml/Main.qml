import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window

    visible: true
    width: configManager.isComplete ? 600 : 400
    height: Math.min(
        Screen.desktopAvailableHeight * 0.9,
        configManager.isComplete ? 250 + Math.min(monitorModel.rowCount(), 2) * 280 : 340
    )
    minimumWidth: 500
    minimumHeight: 350
    title: "Wallpapers"

    property bool loading: false

    Loader {
        id: mainLoader
        anchors.fill: parent

        source: configManager.isComplete
            ? "MainView.qml"
            : "ConfigSetup.qml"
    }
}