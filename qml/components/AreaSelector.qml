import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"

// Selector grande Mercado / Cafeteria de la barra lateral. Con un usuario de una sola area
// queda una placa fija con su nombre.
Item {
    id: root
    property bool low: false

    implicitHeight: low ? 36 : 46

    RowLayout {
        anchors.fill: parent
        spacing: 4
        visible: areaCtrl.canSwitch

        Repeater {
            model: 2
            AbstractButton {
                id: option
                readonly property string area: index === 0 ? "market" : "cafe"
                readonly property bool current: areaCtrl.area === area
                readonly property int pending: area === "cafe" ? marketCtrl.pendingCount : 0

                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 100
                focusPolicy: Qt.NoFocus
                hoverEnabled: true
                onClicked: areaCtrl.area = area

                background: Rectangle {
                    radius: Theme.radius
                    color: option.current ? Theme.areaColor(option.area)
                                          : Theme.tint(Theme.areaColor(option.area), option.hovered ? 0.24 : 0.08)
                    border.width: 2
                    border.color: Theme.areaColor(option.area)
                }
                contentItem: Label {
                    text: Theme.areaName(option.area)
                    font.pixelSize: Theme.compact ? Theme.fontSmall : Theme.fontSize + 1
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    color: option.current ? Theme.onSection : Theme.text
                }
                // Pedidos que esperan, aunque se este en el Mercado.
                Rectangle {
                    visible: option.pending > 0
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.rightMargin: -3
                    anchors.topMargin: -5
                    width: Math.max(18, count.implicitWidth + 8)
                    height: 18
                    radius: 9
                    color: Theme.warning
                    Label {
                        id: count
                        anchors.centerIn: parent
                        text: option.pending
                        color: Theme.onSection
                        font.pixelSize: Theme.fontSmall - 1
                        font.bold: true
                    }
                }
                HelpTip {
                    text: option.area === "cafe"
                          ? qsTr("Trabajar en la Cafetería (Ctrl+M). El número es cuántos pedidos esperan.")
                          : qsTr("Trabajar en el Mercado (Ctrl+M).")
                }
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        visible: !areaCtrl.canSwitch
        radius: Theme.radius
        color: Theme.areaColor(areaCtrl.area)
        Label {
            anchors.centerIn: parent
            text: Theme.areaName(areaCtrl.area)
            font.pixelSize: Theme.fontMedium
            font.bold: true
            color: Theme.onSection
        }
    }
}
