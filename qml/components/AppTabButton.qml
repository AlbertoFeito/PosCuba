import QtQuick 2.12
import QtQuick.Controls 2.12
import "../theme"

TabButton {
    id: control
    property color tone: Theme.accent
    implicitHeight: Theme.controlHeight
    focusPolicy: Qt.NoFocus

    contentItem: Label {
        text: control.text
        font.bold: control.checked
        color: control.checked ? Theme.text : Theme.textMuted
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    background: Rectangle {
        implicitWidth: 100
        color: control.checked ? Theme.tint(control.tone, 0.18) : control.hovered ? Theme.raised : "transparent"
        radius: Theme.radiusSmall
        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 3; color: control.tone; visible: control.checked }
    }
}
