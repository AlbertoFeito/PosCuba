import QtQuick 2.12
import QtQuick.Controls 2.12
import "../theme"

RadioButton {
    id: control
    property color tone: Theme.accent

    spacing: Theme.sp2
    topPadding: Theme.sp1
    bottomPadding: Theme.sp1
    leftPadding: 2
    rightPadding: Theme.sp1
    implicitHeight: Math.max(34, contentItem.implicitHeight + topPadding + bottomPadding)
    opacity: enabled ? 1.0 : 0.45

    indicator: CheckIndicator {
        x: control.leftPadding
        y: Math.round((control.height - height) / 2)
        checked: control.checked
        focused: control.visualFocus
        round: true
        tone: control.tone
    }

    contentItem: Label {
        leftPadding: control.indicator.width + control.spacing
        text: control.text
        font: control.font
        color: Theme.text
        wrapMode: Text.Wrap
        verticalAlignment: Text.AlignVCenter
    }
}
