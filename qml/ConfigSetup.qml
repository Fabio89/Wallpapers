import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    anchors.centerIn: parent
    radius: 12
    color: palette.window
    border.color: palette.mid

    ColumnLayout {
        id: setupLayout
        anchors.centerIn: parent
        anchors.margins: 24
        spacing: 16

        Label {
            text: "Wallpapers configuration"
            font.pixelSize: 24
        }

        Label {
            text: "Please provide your Immich server details."
            wrapMode: Text.WordWrap
        }

        TextField {
            id: baseUrlField
            Layout.fillWidth: true
            placeholderText: "Base URL"
            text: configManager.baseUrl
        }

        TextField {
            id: apiKeyField
            Layout.fillWidth: true
            placeholderText: "API Key"
            echoMode: TextInput.Password
            text: configManager.apiKey
        }

        TextField {
            id: albumNameField
            Layout.fillWidth: true
            placeholderText: "Album Name"
            text: configManager.albumName
        }

        Button {
            text: "Save and Continue"
            Layout.fillWidth: true

            enabled: baseUrlField.text.trim().length > 0
                && apiKeyField.text.trim().length > 0
                && albumNameField.text.trim().length > 0

            onClicked: {
                if (!configManager.saveConfig(
                    baseUrlField.text,
                    apiKeyField.text,
                    albumNameField.text)) {
                    console.error("Failed to save configuration")
                }
            }
        }
    }
}
