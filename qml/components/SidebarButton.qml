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
    property color badgeTone: Theme.section(section)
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
            tone: Theme.section(control.section)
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
        color: control.selected ? Theme.sectionSoft(control.section)
                                : (control.hovered ? Theme.raised : "transparent")
        Rectangle {
            width: 4
            height: parent.height
            color: Theme.section(control.section)
            visible: control.selected
        }
    }

    HelpTip { text: control.tip }
}
