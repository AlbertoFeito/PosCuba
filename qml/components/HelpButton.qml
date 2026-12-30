import QtQuick 2.12
import QtQuick.Controls 2.12
import "../theme"

// Boton «?» que abre el manual en una seccion.
Button {
    id: control
    property string topic: ""

    text: "?"
    font.bold: true
    font.pixelSize: Theme.fontSize + 1
    focusPolicy: Qt.NoFocus
    implicitWidth: 34
    implicitHeight: 34

    onClicked: {
        var w = ApplicationWindow.window
        if (w && w.openHelp)
            w.openHelp(control.topic)
    }

    contentItem: Label {
        text: control.text
        font: control.font
        color: Theme.section("ayuda")
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    background: Rectangle {
        radius: width / 2
        color: control.down ? Theme.selection : (control.hovered ? Theme.sectionSoft("ayuda") : Theme.surface)
        border.color: control.hovered ? Theme.section("ayuda") : Theme.borderStrong
    }

    // help.sections en la expresion: el titulo se relee cuando cambia el usuario.
    HelpTip { text: qsTr("Manual: %1 (F1)").arg(help.sections.length ? help.title(control.topic) : "") }
}
