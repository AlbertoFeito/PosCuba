import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"

// Titulo de un grupo del menu lateral; en ventanas bajas queda como una linea.
Item {
    id: group
    property string text: ""
    property string section: "venta"
    property color tone: Theme.section(section)
    property bool low: ApplicationWindow.window ? ApplicationWindow.window.height < 740 : false

    Layout.fillWidth: true
    implicitHeight: low ? 7 : 24

    Label {
        visible: !group.low
        x: Theme.sp3
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 3
        text: group.text
        color: group.tone
        font.pixelSize: Theme.fontSmall - 2
        font.bold: true
        font.letterSpacing: 1
    }
    Rectangle {
        visible: group.low
        x: Theme.sp3
        width: parent.width - 2 * Theme.sp3
        anchors.verticalCenter: parent.verticalCenter
        height: 1
        color: Theme.tint(group.tone, 0.55)
    }
}
