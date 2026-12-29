import QtQuick 2.12
import "../theme"

// Banda de cabecera de las tablas, con el color suave de la seccion.
Rectangle {
    id: head
    property string section: "venta"

    implicitHeight: 34
    height: 34
    color: Theme.sectionSoft(section)

    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 2
        color: Theme.section(head.section)
    }
}
