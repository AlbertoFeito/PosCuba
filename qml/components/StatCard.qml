import QtQuick 2.12
import QtQuick.Controls 2.12
import "../theme"

// Tarjeta de cifra: franja de color, etiqueta, valor grande y ayuda.
Rectangle {
    id: card
    property color tone: Theme.accent
    property string label: ""
    property string value: ""
    property string hint: ""
    property color valueColor: Theme.text
    property string tip: ""

    implicitHeight: column.implicitHeight + 2 * Theme.sp2
    implicitWidth: 100
    radius: Theme.radius
    color: Theme.surface
    border.color: Theme.border

    Rectangle {
        x: 1
        y: Theme.sp2
        width: 4
        height: parent.height - 2 * Theme.sp2
        radius: 2
        color: card.tone
    }
    Column {
        id: column
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.leftMargin: Theme.sp3
        anchors.rightMargin: Theme.sp2
        anchors.topMargin: Theme.sp2
        spacing: 2
        Label {
            width: parent.width
            text: card.label
            color: Theme.textMuted
            font.pixelSize: Theme.fontSmall
            elide: Text.ElideRight
        }
        Label {
            width: parent.width
            text: card.value
            color: card.valueColor
            font.pixelSize: Theme.fontSize + 5
            font.bold: true
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 12
        }
        // Una etiqueta por linea: "elide" y el ajuste de tamano no actuan en textos de varias lineas.
        Repeater {
            model: card.hint === "" ? [] : card.hint.split("\n")
            delegate: Label {
                width: column.width
                text: modelData
                color: Theme.textMuted
                font.pixelSize: Theme.fontSmall - 1
                fontSizeMode: Text.HorizontalFit
                minimumPixelSize: 9
                elide: Text.ElideRight
            }
        }
    }

    HelpTip { text: card.tip; active: card.tip !== "" }
}
