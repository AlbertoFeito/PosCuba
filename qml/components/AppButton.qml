import QtQuick 2.12
import QtQuick.Controls 2.12
import "../theme"

// Boton comun. kind: "primary", "secondary", "danger", "success", "ghost" o "dangerOutline"
// (accion destructiva siempre visible: contorno y texto rojos, para no competir con la principal).
// tone es el color de la seccion. highlighted o checked marcan la opcion elegida.
Button {
    id: control
    property string kind: "secondary"
    property color tone: Theme.accent
    property string iconName: ""
    property bool keepIcon: false     // icono tambien en ventanas estrechas

    readonly property bool filled: kind === "primary" || kind === "danger" || kind === "success"
    readonly property color fill: kind === "danger" ? Theme.danger : kind === "success" ? Theme.success : tone
    // En ventanas estrechas los botones con texto van sin icono para que quepan.
    readonly property bool withIcon: iconName !== "" && (keepIcon || text === "" || !Theme.compact)
    readonly property bool outline: kind === "dangerOutline"
    readonly property bool chosen: !filled && (highlighted || checked)

    leftPadding: Theme.compact ? Theme.sp2 : Theme.sp3
    rightPadding: Theme.compact ? Theme.sp2 : Theme.sp3
    topPadding: Theme.sp1
    bottomPadding: Theme.sp1
    spacing: Theme.sp2
    // Relleno deshabilitado: color apagado con texto gris (la opacidad dejaba el texto ilegible).
    opacity: enabled || filled ? 1.0 : 0.45

    contentItem: Item {
        // Calculado con los anchos naturales: depender del ancho recortado haria un bucle de layout.
        implicitWidth: (control.withIcon ? 18 : 0) + (control.text !== "" ? Math.ceil(label.implicitWidth) : 0)
                       + (control.withIcon && control.text !== "" ? control.spacing : 0)
        implicitHeight: Math.max(18, label.implicitHeight)
        Row {
            id: row
            anchors.centerIn: parent
            spacing: control.spacing
            AppIcon {
                id: icon
                anchors.verticalCenter: parent.verticalCenter
                visible: control.withIcon
                name: control.iconName
                onFill: control.filled && control.enabled
                size: 18
            }
            Label {
                id: label
                anchors.verticalCenter: parent.verticalCenter
                visible: control.text !== ""
                width: Math.min(Math.ceil(implicitWidth), Math.max(0, control.availableWidth - (icon.visible ? icon.width + control.spacing : 0)))
                text: control.text
                font: control.font
                color: control.outline ? Theme.danger : !control.filled ? Theme.text : control.enabled ? Theme.onSection : Theme.textMuted
                elide: Text.ElideRight
                horizontalAlignment: Text.AlignHCenter
            }
        }
    }

    background: Rectangle {
        implicitWidth: Theme.controlHeight
        implicitHeight: Theme.controlHeight
        radius: Theme.radius
        color: {
            if (control.filled && !control.enabled)
                return Theme.tint(control.fill, 0.22)
            if (control.filled)
                return control.down ? Qt.darker(control.fill, 1.2) : control.hovered ? Qt.lighter(control.fill, 1.12) : control.fill
            if (control.outline)
                return control.down ? Theme.tint(Theme.danger, 0.32)
                                    : control.hovered ? Theme.tint(Theme.danger, 0.18) : "transparent"
            if (control.down)
                return Theme.tint(control.tone, 0.32)
            if (control.chosen)
                return Theme.tint(control.tone, control.hovered ? 0.30 : 0.24)
            if (control.kind === "ghost")
                return control.hovered ? Theme.raised : "transparent"
            return control.hovered ? Theme.raised : Theme.surfaceAlt
        }
        border.color: control.visualFocus ? Theme.text
                      : control.outline ? Theme.danger
                      : control.chosen ? control.tone
                      : control.filled || control.kind === "ghost" ? "transparent"
                      : control.hovered ? control.tone : Theme.borderStrong
        border.width: control.visualFocus || control.chosen ? 2 : 1
        Behavior on color { ColorAnimation { duration: 100 } }
    }
}
