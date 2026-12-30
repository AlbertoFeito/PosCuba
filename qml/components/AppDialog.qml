import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"

// Base de todos los dialogos: cabecera con el color de la seccion, fondo y velo.
Dialog {
    id: dlg
    property string section: "venta"
    property string iconName: ""
    property bool closable: false
    readonly property color tone: Theme.section(section)

    // Lector de barras: con scanSafe una lectura no escribe ni confirma nada en el dialogo.
    property bool scanSafe: false
    property string scanNotice: ""
    function scanRead(code) {
        scanNotice = qsTr("Se leyó el código %1. Guarda o cancela antes de escanear otro.").arg(code)
    }
    onAboutToShow: scanNotice = ""

    footer: Label {
        visible: dlg.scanNotice !== ""
        text: dlg.scanNotice
        wrapMode: Text.Wrap
        padding: Theme.sp3
        font.bold: true
        background: Rectangle {
            color: Theme.tint(Theme.warning, 0.22)
            border.color: Theme.warning
            radius: Theme.radius
        }
    }

    padding: Theme.sp4
    topPadding: Theme.sp3
    modal: true

    background: Rectangle {
        color: Theme.surface
        border.color: Theme.borderStrong
        radius: Theme.radiusLarge
    }

    header: Item {
        visible: dlg.title !== ""
        implicitWidth: 200
        implicitHeight: 55
        Rectangle {
            x: 1
            y: 1
            width: parent.width - 2
            height: parent.height - 1
            radius: Theme.radiusLarge - 1
            color: Theme.sectionSoft(dlg.section)
            // Esquinas inferiores rectas
            Rectangle {
                anchors.bottom: parent.bottom
                width: parent.width
                height: parent.radius
                color: parent.color
            }
            Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 2; color: dlg.tone }
        }
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: Theme.sp4
            anchors.rightMargin: Theme.sp3
            spacing: Theme.sp3
            IconTile {
                name: dlg.iconName !== "" ? dlg.iconName : Theme.sectionIcon(dlg.section)
                tone: dlg.tone
                size: 34
            }
            Label {
                Layout.fillWidth: true
                text: dlg.title
                font.pixelSize: Theme.fontMedium
                font.bold: true
                color: Theme.text
                elide: Text.ElideRight
            }
            AppButton {
                visible: dlg.closable
                kind: "ghost"
                iconName: "close"
                focusPolicy: Qt.NoFocus
                onClicked: dlg.close()
            }
        }
    }

    Overlay.modal: Rectangle { color: Theme.overlay }
}
