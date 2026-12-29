import QtQuick 2.12
import "../theme"

// Cuadro o circulo de las casillas y opciones.
Rectangle {
    id: box
    property bool checked: false
    property bool focused: false
    property bool round: false
    property color tone: Theme.accent

    implicitWidth: 22
    implicitHeight: 22
    radius: round ? 11 : Theme.radiusSmall
    color: checked && !round ? tone : Theme.field
    border.color: checked || focused ? tone : Theme.borderStrong
    border.width: focused ? 2 : 1

    AppIcon {
        anchors.centerIn: parent
        visible: box.checked && !box.round
        name: "check"
        onFill: true
        size: 16
    }
    Rectangle {
        anchors.centerIn: parent
        visible: box.checked && box.round
        width: 12
        height: 12
        radius: 6
        color: box.tone
    }
}
