import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"

// Cabecera de pantalla: ficha de la seccion, titulo, subtitulo y acciones a la derecha.
RowLayout {
    id: header
    property string section: "venta"
    property string title: ""
    property string subtitle: ""
    property color subtitleColor: Theme.textMuted
    property string subtitleTip: ""
    default property alias actions: actionsRow.data

    // Pantalla de un area (Mercado o Cafeteria): el titulo la nombra y toma su color.
    property bool areaBound: false
    // Las pantallas comunes a las dos areas van en tono neutro.
    readonly property bool common: Theme.areas && (section === "caja" || section === "clientes"
                                                   || section === "gastos" || section === "reportes")
    readonly property bool inArea: areaBound && Theme.areas

    spacing: Theme.sp3

    IconTile {
        name: Theme.sectionIcon(header.section)
        tone: header.inArea ? Theme.areaColor(Theme.area)
              : Theme.section(header.common ? "estado" : header.section)
        size: 44
        Layout.alignment: Qt.AlignVCenter
    }
    ColumnLayout {
        Layout.fillWidth: true
        Layout.minimumWidth: 90
        spacing: 0
        Label {
            Layout.fillWidth: true
            text: header.inArea ? qsTr("%1 · %2").arg(header.title).arg(Theme.areaName(Theme.area)) : header.title
            color: header.inArea ? Theme.areaColor(Theme.area) : Theme.text
            font.pixelSize: Theme.fontLarge
            font.bold: true
            elide: Text.ElideRight
        }
        Label {
            Layout.fillWidth: true
            visible: text !== ""
            text: header.subtitle
            color: header.subtitleColor
            font.pixelSize: Theme.fontSmall
            elide: Text.ElideRight
            HelpTip { text: header.subtitleTip; active: header.subtitleTip !== "" }
        }
    }
    RowLayout {
        id: actionsRow
        spacing: Theme.sp2
    }
}
