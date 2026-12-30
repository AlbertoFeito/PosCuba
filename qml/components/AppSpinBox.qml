import QtQuick 2.12
import QtQuick.Controls 2.12
import "../theme"

SpinBox {
    id: control
    property color tone: Theme.accent
    property var scanSafe: undefined    // ver AppTextField

    implicitWidth: 120
    implicitHeight: Theme.controlHeight
    leftPadding: 34
    rightPadding: 34

    contentItem: TextInput {
        text: control.textFromValue(control.value, control.locale)
        font: control.font
        color: Theme.text
        selectionColor: Theme.selection
        selectedTextColor: Theme.text
        horizontalAlignment: Qt.AlignHCenter
        verticalAlignment: Qt.AlignVCenter
        readOnly: !control.editable
        validator: control.validator
        inputMethodHints: Qt.ImhDigitsOnly
    }

    down.indicator: Rectangle {
        x: 2
        y: 2
        width: 32
        height: control.height - 4
        radius: Theme.radiusSmall
        color: control.down.pressed ? Theme.selection : Theme.raised
        AppIcon { anchors.centerIn: parent; name: "minus"; size: 16 }
    }
    up.indicator: Rectangle {
        x: control.width - width - 2
        y: 2
        width: 32
        height: control.height - 4
        radius: Theme.radiusSmall
        color: control.up.pressed ? Theme.selection : Theme.raised
        AppIcon { anchors.centerIn: parent; name: "add"; size: 16 }
    }

    background: FieldBackground {
        focused: control.activeFocus
        tone: control.tone
    }
}
