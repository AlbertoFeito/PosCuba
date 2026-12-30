import QtQuick 2.12
import QtQuick.Controls 2.12
import "../theme"

// Lista o pantalla sin datos: icono apagado, titulo y pista.
Column {
    id: empty
    property string iconName: "info"
    property string title: ""
    property string hint: ""

    spacing: Theme.sp2
    width: parent ? Math.max(0, Math.min(420, parent.width - 2 * Theme.sp3)) : 320

    AppIcon {
        anchors.horizontalCenter: parent.horizontalCenter
        name: empty.iconName
        size: Theme.sp6
        opacity: 0.35
    }
    Label {
        width: parent.width
        visible: text !== ""
        text: empty.title
        font.pixelSize: Theme.fontMedium
        font.bold: true
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
    }
    Label {
        width: parent.width
        visible: text !== ""
        text: empty.hint
        color: Theme.textMuted
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
    }
}
