import QtQuick 2.12
import QtQuick.Controls 2.12
import "../theme"

// Pildora de texto sobre un color.
Rectangle {
    id: badge
    property string text: ""
    property color tone: Theme.accent
    property color textColor: Theme.onSection

    implicitHeight: 20
    implicitWidth: Math.max(implicitHeight, label.implicitWidth + 2 * Theme.sp2)
    radius: height / 2
    color: tone

    Label {
        id: label
        anchors.centerIn: parent
        text: badge.text
        color: badge.textColor
        font.pixelSize: Theme.fontSmall - 1
        font.bold: true
    }
}
