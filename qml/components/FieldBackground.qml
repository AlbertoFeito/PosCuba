import QtQuick 2.12
import "../theme"

// Fondo comun de los campos.
Rectangle {
    property bool focused: false
    property bool hovered: false
    property color tone: Theme.accent

    implicitWidth: 140
    implicitHeight: Theme.controlHeight
    radius: Theme.radius
    color: enabled ? Theme.field : Theme.surfaceAlt
    border.color: focused ? tone : hovered ? Theme.borderStrong : Theme.border
    border.width: focused ? 2 : 1
    Behavior on border.color { ColorAnimation { duration: 100 } }
}
