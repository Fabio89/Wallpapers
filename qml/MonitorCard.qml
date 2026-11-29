
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: card

    required property string monitorName
    required property url modelImageUrl

    implicitWidth: 300
    implicitHeight: 230

    radius: 12
    color: "#252525"
    border.color: "#3a3a3a"
    border.width: 1

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 10

        // Current wallpaper preview
        Image {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 100

            source: card.modelImageUrl
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
            cache: true

            onStatusChanged: {
                console.log("Image status:", status,
                    "URL:", source,
                    "Error:", status === Image.Error ? "Failed to load" : "")
            }

            Rectangle {
                anchors.fill: parent
                color: "#303030"
                visible: parent.status !== Image.Ready
                radius: 6

                Label {
                    anchors.centerIn: parent
                    text: parent.parent.status === Image.Loading
                        ? "Loading..."
                        : "No wallpaper"
                    color: "#aaaaaa"
                }
            }

            // Clip the image to rounded corners.
            layer.enabled: true
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 3

            Label {
                Layout.fillWidth: true
                text: card.monitorName
                color: "#ffffff"
                font.pixelSize: 15
                font.bold: true
                elide: Text.ElideRight
            }
        }
    }
}
