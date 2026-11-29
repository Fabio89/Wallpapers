import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Frame {
    id: root

    required property var updater

    Layout.fillWidth: true

    ColumnLayout {
        width: parent.width
        spacing: 12

        RowLayout {
            Layout.fillWidth: true

            Label {
                text: "Application updates"
                font.pixelSize: 15
                font.bold: true
            }

            Item {
                Layout.fillWidth: true
            }

            Button {
                text: "Check now"
                enabled: updater.available

                onClicked: updater.checkForUpdates()
            }
        }

        Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap

            text: "Check for new versions of Wallpapers and install updates."
        }
    }
}