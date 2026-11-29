import QtQuick
import QtQuick.Controls
import QtQuick.Window

Window {
    id: window

    property string monitorIdentifier: ""

    width: badge.width
    height: badge.height

    color: "transparent"
    flags: Qt.FramelessWindowHint
        | Qt.WindowStaysOnTopHint
        | Qt.Tool
        | Qt.WindowTransparentForInput

    Rectangle {
        id: badge

        width: label.implicitWidth + 32
        height: label.implicitHeight + 24
        anchors.centerIn: parent

        radius: 18
        color: "#e6222222"
        border.color: "#66ffffff"
        border.width: 1

        Text {
            id: label

            anchors.centerIn: parent
            text: window.monitorIdentifier
            color: "white"
            font.pixelSize: 40
            font.bold: true
        }
    }
}