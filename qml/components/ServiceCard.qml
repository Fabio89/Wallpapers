import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Frame {
    id: root

    required property var serviceManager

    Layout.fillWidth: true

    ColumnLayout {
        width: parent.width
        spacing: 12

        RowLayout {
            Layout.fillWidth: true

            Label {
                text: "Background service"
                font.pixelSize: 15
                font.bold: true
            }

            Item {
                Layout.fillWidth: true
            }

            Label {
                text: {
                    if (serviceManager.busy)
                        return "Working..."

                    if (serviceManager.running)
                        return "Running"

                    if (serviceManager.installed)
                        return "Installed"

                    return "Not installed"
                }

                color: serviceManager.running
                    ? "green" : palette.text
            }
        }

        Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap

            text: "Automatically update your desktop wallpapers daily, even when this application is closed."
        }

        RowLayout {
            Layout.fillWidth: true

            Button {
                Layout.fillWidth: true

                text: serviceManager.installed
                    ? "Uninstall service"
                    : "Install service"

                enabled: !serviceManager.busy

                onClicked: {
                    if (serviceManager.installed)
                        serviceManager.uninstall()
                    else
                        serviceManager.install()
                }
            }

            Button {
                text: "Run now"
                enabled: serviceManager.installed
                    && !serviceManager.busy

                onClicked: serviceManager.runNow()
            }
        }
    }
}