import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

// A como se ha comprado un producto, de la compra mas reciente a la mas antigua.
AppDialog {
    section: "compras"
    id: dlg
    onAboutToShow: help.enter("compras")
    onAboutToHide: help.leave("compras")

    property string productName: ""
    property var rows: []

    function openFor(id, name) {
        productName = name
        rows = purchaseCtrl.priceHistory(id)
        history.currentIndex = 0
        open()
    }

    title: qsTr("Precios de compra")
    modal: true
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(780, parent.width - 40)
    height: Math.min(560, parent.height - 40)
    closePolicy: Popup.CloseOnEscape
    onOpened: history.forceActiveFocus()

    ColumnLayout {
        anchors.fill: parent
        spacing: 8

        Label {
            Layout.fillWidth: true
            text: dlg.productName
            font.bold: true
            font.pixelSize: Theme.fontSize + 2
            elide: Text.ElideRight
        }

        TableHeader {
            section: "compras"
            Layout.fillWidth: true
            height: 34
            Row {
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                Label { width: 140; height: parent.height; verticalAlignment: Text.AlignVCenter; text: qsTr("Fecha"); font.bold: true; color: Theme.textMuted }
                Label { width: history.supplierWidth; height: parent.height; verticalAlignment: Text.AlignVCenter; text: qsTr("Proveedor"); font.bold: true; color: Theme.textMuted }
                Label { width: 90; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Cantidad"); font.bold: true; color: Theme.textMuted }
                Label { width: 100; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Costo"); font.bold: true; color: Theme.textMuted }
                Label {
                    width: 100; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight
                    text: qsTr("Cambio"); font.bold: true; color: Theme.textMuted
                    HelpTip { text: qsTr("Cuánto subió (rojo) o bajó (verde) el costo frente a la compra anterior.") }
                }
            }
        }

        ListView {
            id: history
            readonly property int supplierWidth: Math.max(120, width - 20 - 140 - 90 - 100 - 100)
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: dlg.rows
            highlightMoveDuration: 0
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar { }
            delegate: Rectangle {
                width: history.width
                height: 36
                color: ListView.isCurrentItem ? Theme.selected("inventario") : (index % 2 ? Theme.surfaceAlt : Theme.surface)
                Row {
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10
                    Label { width: 140; height: parent.height; verticalAlignment: Text.AlignVCenter; text: modelData.dateText }
                    Label { width: history.supplierWidth; height: parent.height; verticalAlignment: Text.AlignVCenter; text: modelData.supplierName || "—"; elide: Text.ElideRight }
                    Label { width: 90; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: modelData.qtyText }
                    Label { width: 100; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: modelData.costText; font.bold: true }
                    Label {
                        width: 100; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight
                        text: modelData.changeText
                        color: modelData.increased ? Theme.danger : modelData.decreased ? Theme.success : Theme.textMuted
                    }
                }
            }
            EmptyState {
                parent: history
                iconName: Theme.sectionIcon("compras")
                anchors.centerIn: parent
                visible: history.count === 0
                hint: qsTr("Este producto todavía no tiene compras con costo.")
            }
        }

        RowLayout {
            Layout.alignment: Qt.AlignRight
            AppButton { tone: Theme.section("compras"); text: qsTr("Cerrar (Esc)"); onClicked: dlg.close() }
        }
    }
}
