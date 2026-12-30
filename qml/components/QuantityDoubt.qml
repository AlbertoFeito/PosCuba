import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"

// Pregunta antes de guardar una cantidad poco creible. Solo se acepta con un clic o Alt+S:
// el Enter (y el Tab + Enter) de un lector nunca la acepta.
Rectangle {
    id: box
    property string text: ""
    signal confirmed()
    signal rejected()

    visible: text !== ""
    implicitHeight: column.implicitHeight + 2 * Theme.sp3
    radius: Theme.radius
    color: Theme.tint(Theme.warning, 0.22)
    border.color: Theme.warning

    Shortcut {
        sequence: "Alt+S"
        enabled: box.visible
        onActivated: box.confirmed()
    }

    ColumnLayout {
        id: column
        x: Theme.sp3
        y: Theme.sp3
        width: parent.width - 2 * Theme.sp3
        spacing: Theme.sp2
        Label {
            Layout.fillWidth: true
            text: box.text
            wrapMode: Text.Wrap
            font.bold: true
        }
        // A la izquierda: un doble clic en Guardar no cae sobre estos botones.
        RowLayout {
            spacing: Theme.sp2
            AppButton {
                tone: Theme.warning
                text: qsTr("Corregir")
                focusPolicy: Qt.NoFocus
                onClicked: box.rejected()
            }
            AppButton {
                objectName: "confirmDoubt"
                tone: Theme.warning
                text: qsTr("Sí, es correcta (Alt+S)")
                focusPolicy: Qt.NoFocus
                onClicked: box.confirmed()
            }
        }
    }
}
