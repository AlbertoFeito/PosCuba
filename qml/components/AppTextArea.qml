import QtQuick 2.12
import QtQuick.Controls 2.12
import "../theme"

TextArea {
    id: control
    property color tone: Theme.accent

    padding: Theme.sp2
    color: enabled ? Theme.text : Theme.textMuted
    placeholderTextColor: Theme.textMuted
    selectionColor: Theme.selection
    selectedTextColor: Theme.text

    background: FieldBackground {
        focused: control.activeFocus
        hovered: control.hovered
        tone: control.tone
    }
}
