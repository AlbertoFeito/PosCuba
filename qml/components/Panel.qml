import QtQuick 2.12
import "../theme"

// Superficie con borde. Con tone pinta una franja arriba.
Rectangle {
    id: panel
    property color tone: "transparent"

    color: Theme.surface
    border.color: Theme.border
    radius: Theme.radius

    Rectangle {
        visible: panel.tone.a > 0
        x: panel.radius
        y: 0
        width: Math.max(0, panel.width - 2 * panel.radius)
        height: 3
        color: panel.tone
    }
}
