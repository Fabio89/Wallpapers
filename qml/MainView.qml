import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    anchors.fill: parent
    anchors.margins: 24
    spacing: 12

    UpdaterCard {
        updater: appUpdater
        visible: appUpdater.available
    }

    ServiceCard {
        serviceManager: wallpaperServiceManager
    }

    RowLayout {
        Label {
            text: "Connected monitors: " + monitorModel.rowCount()
            font.pixelSize: 20
        }

        Item {
            Layout.fillWidth: true
        }

        Button {
            text: "🛈 Identify monitors"
            onClicked: identificationController.identify()
        }
    }

    ListView {
        id: monitorList

        Layout.fillWidth: true
        Layout.fillHeight: true

        orientation: ListView.Vertical
        spacing: 12
        clip: true

        model: monitorModel

        delegate: MonitorCard {
            required property string monitorId
            required property string name
            required property url imageUrl
            required property var resolution

            monitorName: name
            modelImageUrl: imageUrl
            width: ListView.view.width
            height: 230
        }
    }

    RowLayout {
        Button {
            text: "Refresh monitors"
            onClicked: monitorModel.refresh()
        }

        Item {
            Layout.fillWidth: true
        }

        Button {
            text: "Apply"
            onClicked: wallpaperManager.applyDailySelection()
        }
    }

    Component.onCompleted: {
        backend.initialise()
        wallpaperManager.loadOrGenerateDailySelection()
    }
}
