import QtQuick 2.12
import "../theme"

// Ficha de color con icono.
Rectangle {
    id: tile
    property string name: ""
    property color tone: Theme.accent
    property int size: 34

    implicitWidth: size
    implicitHeight: size
    width: size
    height: size
    radius: Theme.radius
    color: tone

    AppIcon {
        anchors.centerIn: parent
        name: tile.name
        onFill: true
        size: Math.round(tile.size * 0.62)
    }
}
