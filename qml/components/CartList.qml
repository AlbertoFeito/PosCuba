import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"

// Lista del carrito. compactRows: filas de dos lineas con botones de cantidad (para columnas angostas).
Rectangle {
    id: root
    property bool compactRows: false
    property string lastSaleText: ""

    property alias currentIndex: list.currentIndex
    property alias currentItem: list.currentItem
    readonly property alias count: list.count

    // Anchos de columna (mas justos en ventanas estrechas para dejar sitio al nombre)
    readonly property int numW: Theme.compact ? 28 : 36
    readonly property int qtyW: Theme.compact ? 82 : 120
    readonly property int priceW: Theme.compact ? 76 : 110
    readonly property int totalW: Theme.compact ? 92 : 130

    signal lineClicked()
    signal lineDoubleClicked()
    signal rejected(string message)

    function changeQty(row, delta) {
        var r = saleCtrl.changeQty(row, delta)
        if (!r.ok && r.error !== "")
            root.rejected(r.error)
    }

    function positionViewAtIndex(row, mode) { list.positionViewAtIndex(row, mode) }
    function incrementCurrentIndex() { list.incrementCurrentIndex() }
    function decrementCurrentIndex() { list.decrementCurrentIndex() }

    color: Theme.surface
    border.color: Theme.border
    radius: Theme.radius
    clip: true

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 1
        spacing: 0

        TableHeader {
            Layout.fillWidth: true
            section: "venta"
            visible: !root.compactRows
            Row {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                Label { width: root.numW; height: parent.height; verticalAlignment: Text.AlignVCenter; text: "#"; font.bold: true; color: Theme.textMuted }
                Label { width: list.nameWidth; height: parent.height; verticalAlignment: Text.AlignVCenter; text: qsTr("Producto"); font.bold: true; color: Theme.textMuted }
                Label { width: root.qtyW; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Cantidad"); font.bold: true; color: Theme.textMuted; HelpTip { text: qsTr("Cantidad y unidad de cada línea. Doble clic en una línea para cambiarla.") } }
                Label { width: root.priceW; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Precio"); font.bold: true; color: Theme.textMuted }
                Label { width: root.totalW; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Importe"); font.bold: true; color: Theme.textMuted; HelpTip { text: qsTr("Cantidad × precio de la línea, antes del descuento general.") } }
            }
        }

        ListView {
            id: list
            readonly property int nameWidth: Math.max(Theme.compact ? 110 : 140, width - 24 - root.numW - root.qtyW - root.priceW - root.totalW)
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: saleCtrl.cart
            highlightMoveDuration: 0
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar { }
            onCountChanged: if (count === 0) currentIndex = -1

            // Mercado: un bloque por area (las lineas vienen ordenadas, primero Mercado).
            section.property: root.compactRows ? "area" : ""
            section.labelPositioning: ViewSection.InlineLabels | ViewSection.CurrentLabelAtStart
            section.delegate: Rectangle {
                width: list.width
                height: 30
                color: Theme.tint(Theme.areaColor(section), Theme.dark ? 0.28 : 0.20)
                Rectangle { width: parent.width; height: 2; anchors.bottom: parent.bottom; color: Theme.areaColor(section) }
                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: Theme.sp3
                    anchors.rightMargin: Theme.sp3
                    Label { Layout.fillWidth: true; text: Theme.areaName(section); font.bold: true }
                    Label {
                        text: section === "cafe" ? saleCtrl.cafeSubtotalText : saleCtrl.marketSubtotalText
                        font.bold: true
                    }
                }
            }

            delegate: Rectangle {
                id: line
                readonly property string lineName: model.name
                readonly property string lineUnit: model.unit
                width: list.width
                height: root.compactRows ? 66 : 46
                color: ListView.isCurrentItem ? Theme.selected("venta") : (index % 2 ? Theme.surfaceAlt : Theme.surface)

                // Franja del area de la linea (en la Tienda, la de la linea elegida).
                Rectangle {
                    width: line.ListView.isCurrentItem ? 6 : 4
                    height: parent.height
                    color: Theme.areaColor(model.area)
                    visible: root.compactRows || line.ListView.isCurrentItem
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: { list.currentIndex = index; root.lineClicked() }
                    onDoubleClicked: { list.currentIndex = index; root.lineDoubleClicked() }
                }

                Row {
                    visible: !root.compactRows
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    Label { width: root.numW; height: parent.height; verticalAlignment: Text.AlignVCenter; text: index + 1; color: Theme.textMuted }
                    Column {
                        width: list.nameWidth
                        anchors.verticalCenter: parent.verticalCenter
                        Label { width: parent.width; text: model.name; elide: Text.ElideRight; font.pixelSize: Theme.fontSize + 1 }
                        Label {
                            width: parent.width
                            visible: model.stockShort
                            text: qsTr("stock insuficiente")
                            color: Theme.warning
                            font.pixelSize: Theme.fontSmall - 1
                        }
                    }
                    Label { width: root.qtyW; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: model.qtyText + " " + model.unit; font.pixelSize: Theme.fontSize + 1 }
                    Label { width: root.priceW; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: model.priceText; color: Theme.textMuted }
                    Label { width: root.totalW; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: model.totalText; font.bold: true; font.pixelSize: Theme.fontSize + 1 }
                }

                // Dos renglones: nombre e importe arriba; cantidad y botones debajo (cabe en 300 px).
                ColumnLayout {
                    visible: root.compactRows
                    anchors.fill: parent
                    anchors.leftMargin: Theme.sp3
                    anchors.rightMargin: Theme.sp2
                    anchors.topMargin: Theme.sp1
                    anchors.bottomMargin: Theme.sp1
                    spacing: 0

                    RowLayout {
                        Layout.fillWidth: true
                        Label { Layout.fillWidth: true; text: model.name; elide: Text.ElideRight; font.pixelSize: Theme.fontSize + 1 }
                        Label { text: model.totalText; font.bold: true; font.pixelSize: Theme.fontSize + 1 }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Theme.sp1
                        Label {
                            Layout.fillWidth: true
                            text: model.stockShort ? qsTr("%1 %2 · stock insuficiente").arg(model.qtyText).arg(model.unit)
                                                   : qsTr("%1 %2 × %3").arg(model.qtyText).arg(model.unit).arg(model.priceText)
                            color: model.stockShort ? Theme.warning : Theme.textMuted
                            font.pixelSize: Theme.fontSmall
                            elide: Text.ElideRight
                        }
                        AppButton {
                            Layout.preferredWidth: 34
                            Layout.preferredHeight: 34
                            leftPadding: 0
                            rightPadding: 0
                            iconName: "minus"
                            focusPolicy: Qt.NoFocus
                            onClicked: { list.currentIndex = index; root.changeQty(index, -1); root.lineClicked() }
                        }
                        AppButton {
                            Layout.preferredWidth: 34
                            Layout.preferredHeight: 34
                            leftPadding: 0
                            rightPadding: 0
                            iconName: "add"
                            enabled: !model.atMax
                            focusPolicy: Qt.NoFocus
                            onClicked: { list.currentIndex = index; root.changeQty(index, 1); root.lineClicked() }
                        }
                        AppButton {
                            Layout.preferredWidth: 34
                            Layout.preferredHeight: 34
                            leftPadding: 0
                            rightPadding: 0
                            kind: "ghost"
                            iconName: "trash"
                            focusPolicy: Qt.NoFocus
                            onClicked: { saleCtrl.removeLine(index); root.lineClicked() }
                        }
                    }
                }
            }

            Column {
                parent: list
                anchors.centerIn: parent
                width: parent.width - 2 * Theme.sp4
                visible: list.count === 0
                spacing: Theme.sp2
                Label {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    visible: root.lastSaleText !== ""
                    text: root.lastSaleText
                    font.pixelSize: root.compactRows ? 28 : 26
                    font.bold: true
                    color: Theme.success
                }
                EmptyState {
                    anchors.horizontalCenter: parent.horizontalCenter
                    visible: !(root.compactRows && root.lastSaleText !== "")
                    iconName: "sale"
                    hint: root.compactRows ? qsTr("Toca un botón o escanea un producto.") : qsTr("Escanea un producto para empezar.")
                }
            }
        }
    }
}
