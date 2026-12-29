import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import QtQuick.Window 2.12
import "theme"
import "components"

// Ventana autonoma (no usa app ni help): ya hay una copia abierta.
ApplicationWindow {
    id: window
    visible: true
    width: 460
    height: 240
    minimumWidth: 460
    minimumHeight: 240
    title: qsTr("PosCuba ya está abierto")
    color: Theme.bg
    font.pixelSize: Theme.fontSize

    palette.window: Theme.bg
    palette.windowText: Theme.text
    palette.text: Theme.text
    palette.buttonText: Theme.text

    Shortcut { sequence: "Esc"; onActivated: Qt.quit() }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.sp4
        spacing: Theme.sp3

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.sp3
            IconTile {
                name: "alert"
                tone: Theme.warning
                size: 44
                Layout.alignment: Qt.AlignTop
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: Theme.sp2
                Label {
                    Layout.fillWidth: true
                    text: qsTr("Ya está abierto")
                    font.pixelSize: Theme.fontMedium
                    font.bold: true
                }
                Label {
                    Layout.preferredWidth: 340
                    wrapMode: Text.Wrap
                    text: qsTr("PosCuba o PosCuba Mercado ya está abierto en esta computadora. Las dos comparten los datos: usa la ventana que está abierta o ciérrala antes de abrir otra.")
                    color: Theme.textMuted
                }
            }
        }
        Item { Layout.fillHeight: true }
        PrimaryButton {
            id: ok
            Layout.alignment: Qt.AlignRight
            text: qsTr("Entendido")
            focus: true
            onClicked: Qt.quit()
            Keys.onReturnPressed: Qt.quit()
            Keys.onEnterPressed: Qt.quit()
        }
    }

    onClosing: Qt.quit()
    Component.onCompleted: ok.forceActiveFocus()
}
