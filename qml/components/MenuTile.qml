import QtQuick 2.12
import QtQuick.Controls 2.12
import "../theme"

// Boton del menu de Mercado: color de la categoria, nombre, precio y raciones.
Rectangle {
    id: tile
    property string name: ""
    property string priceText: ""
    property string portionsText: ""     // vacio en productos cerrados
    property bool soldOut: false
    property bool low: false
    property color tone: Theme.accent
    signal clicked()

    radius: Theme.radius
    color: Theme.tint(tone, area.pressed ? 0.36 : area.containsMouse ? 0.26 : soldOut ? 0.07 : 0.16)
    border.color: area.containsMouse ? tone : low && !soldOut ? Theme.warning : Theme.border
    border.width: low && !soldOut ? 2 : 1

    Rectangle {
        x: 1
        y: Theme.sp2
        width: 5
        height: parent.height - 2 * Theme.sp2
        radius: 2
        color: tile.tone
        opacity: tile.soldOut ? 0.4 : 1.0
    }

    Label {
        x: Theme.sp3
        y: Theme.sp1 + 2
        width: parent.width - Theme.sp3 - Theme.sp2
        text: tile.name
        font.bold: true
        wrapMode: Text.Wrap
        maximumLineCount: 2
        elide: Text.ElideRight
        opacity: tile.soldOut ? 0.55 : 1.0
    }
    Label {
        id: price
        x: Theme.compact ? Theme.sp3 - 2 : Theme.sp3
        anchors.bottom: parent.bottom
        anchors.bottomMargin: Theme.sp1
        text: tile.priceText
        font.pixelSize: Theme.fontMedium + (Theme.compact ? 0 : 2)
        font.bold: true
        opacity: tile.soldOut ? 0.55 : 1.0
    }
    Label {
        anchors.right: parent.right
        anchors.rightMargin: Theme.sp1 + 1
        anchors.baseline: price.baseline
        width: Math.min(implicitWidth, parent.width - price.x - price.width - 2 * Theme.sp1)
        horizontalAlignment: Text.AlignRight
        elide: Text.ElideRight
        text: tile.soldOut ? qsTr("Agotado")
              : tile.portionsText === "" ? ""
              : tile.portionsText === "1" ? qsTr("1 queda") : qsTr("%1 quedan").arg(tile.portionsText)
        color: tile.soldOut ? Theme.danger : tile.low ? Theme.warning : Theme.textMuted
        font.pixelSize: Theme.compact ? Theme.fontSmall - 1 : Theme.fontSmall
        font.bold: tile.soldOut || tile.low
    }

    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        onClicked: tile.clicked()
    }
}
