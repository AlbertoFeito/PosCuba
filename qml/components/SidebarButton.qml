import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"

// Entrada del menu lateral: ficha de la seccion, texto, contador y atajo.
ItemDelegate {
    id: control
    property bool selected: false
    property string section: "venta"
    property string shortcutText: ""
    property string badge: ""
    property color tone: Theme.section(section)     // color de la ficha y de la seleccion
    property color badgeTone: tone
    property string tip: ""

    implicitHeight: 40
    leftPadding: Theme.sp3
    rightPadding: Theme.sp2
    topPadding: 2
    bottomPadding: 2
    focusPolicy: Qt.NoFocus

    contentItem: RowLayout {
        spacing: Theme.sp2
        IconTile {
            name: Theme.sectionIcon(control.section)
            tone: control.tone
            size: 26
            radius: Theme.radiusSmall
        }
        Label {
            text: control.text
            font.bold: control.selected
            color: Theme.text
            Layout.fillWidth: true
            elide: Text.ElideRight
        }
        Badge {
            visible: control.badge !== ""
            text: control.badge
            tone: control.badgeTone
        }
        Label {
            visible: !Theme.compact && control.badge === ""
            text: control.shortcutText
            font.pixelSize: Theme.fontSmall - 2
            color: Theme.textMuted
        }
    }

    background: Rectangle {
        color: control.selected ? Theme.tint(control.tone, Theme.dark ? 0.20 : 0.18)
                                : (control.hovered ? Theme.raised : "transparent")
        Rectangle {
            width: 4
            height: parent.height
            color: control.tone
            visible: control.selected
        }
    }

    HelpTip { text: control.tip }
}
