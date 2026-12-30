import QtQuick 2.12
import QtQuick.Controls 2.12
import "../theme"

TextField {
    id: control
    property color tone: Theme.accent
    // Lector de barras (ScanGuard): true = una lectura no se escribe aqui; false = la acepta
    // aunque este en un dialogo protegido (buscadores). Sin definir = lo que diga el dialogo.
    property var scanSafe: undefined

    leftPadding: Theme.sp3
    rightPadding: Theme.sp3
    topPadding: Theme.sp1
    bottomPadding: Theme.sp1
    verticalAlignment: TextInput.AlignVCenter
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
