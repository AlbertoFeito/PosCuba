import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

Item {
    id: root

    readonly property bool interactive: visible && !purchaseDialog.visible && !adjustDialog.visible
                                        && !priceHistoryDialog.visible && !moveDialog.visible
                                        && !transferDialog.visible
    readonly property bool hasSelection: inventoryCtrl.selectedProduct.id !== undefined
    readonly property bool market: app.marketEdition === true
    readonly property bool supplies: inventoryCtrl.view === "supply"
    readonly property bool cafeArea: areaCtrl.area === "cafe"

    function showArea(area) {
        inventoryCtrl.view = area
        list.currentIndex = -1
        list.currentIndex = list.count > 0 ? 0 : -1
        root.syncSelection()
    }

    // Traslado a la otra area (solo cerrados de venta y con existencia).
    readonly property bool canTransfer: market && !supplies && hasSelection && supplyCtrl.canTransfer
                                        && inventoryCtrl.selectedProduct.stockMilli > 0

    function openTransfer() {
        if (canTransfer)
            transferDialog.openFor(inventoryCtrl.selectedProduct.id, areaCtrl.area)
    }

    function openMove() {
        if (root.market && !root.cafeArea && hasSelection && inventoryCtrl.selectedProduct.stockMilli > 0)
            moveDialog.openFor(inventoryCtrl.selectedProduct.id)
    }

    function notify(message, isError) {
        var w = ApplicationWindow.window
        if (w && w.showToast)
            w.showToast(message, isError)
    }

    function focusSearch() {
        searchField.forceActiveFocus()
        searchField.selectAll()
    }

    function syncSelection() {
        inventoryCtrl.selectedProductId = inventoryCtrl.products.idAt(list.currentIndex)
    }

    // Tras recargar el modelo la lista pierde la fila actual: se restaura por id.
    function restoreSelection(productId) {
        var row = inventoryCtrl.products.rowOfId(productId)
        list.currentIndex = row
        if (row >= 0)
            list.positionViewAtIndex(row, ListView.Contain)
        else
            root.syncSelection()
    }

    function openPurchase() {
        if (hasSelection)
            purchaseDialog.openFor(inventoryCtrl.selectedProduct)
    }

    function openAdjust() {
        if (hasSelection)
            adjustDialog.openFor(inventoryCtrl.selectedProduct)
    }

    onVisibleChanged: {
        if (visible) {
            var keep = inventoryCtrl.selectedProductId
            inventoryCtrl.reload()
            restoreSelection(keep)
            focusSearch()
        }
    }

    Shortcut { sequence: "F2"; enabled: root.interactive; onActivated: root.focusSearch() }
    Shortcut { sequence: "F5"; enabled: root.interactive; onActivated: root.openPurchase() }
    Shortcut { sequence: "F6"; enabled: root.interactive; onActivated: root.openAdjust() }

    Timer {
        id: searchDebounce
        interval: 200
        onTriggered: {
            inventoryCtrl.searchText = searchField.text
            list.currentIndex = list.count > 0 ? 0 : -1
            root.syncSelection()
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 20

        // ---------- Lista de productos ----------
        ColumnLayout {
            Layout.fillHeight: true
            Layout.fillWidth: true
            Layout.preferredWidth: Theme.compact ? 55 : 50
            spacing: Theme.spacing

            ScreenHeader {
                Layout.fillWidth: true
                section: "inventario"
                areaBound: true
                title: qsTr("Inventario")
                subtitle: qsTr("Entradas, ajustes e historial")
                HelpButton { topic: "inventario" }
            }

            RowLayout {
                visible: root.market && root.cafeArea
                Layout.fillWidth: true
                spacing: Theme.sp2
                AppButton {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 100
                    keepIcon: true
                    iconName: "sale"
                    text: inventoryCtrl.lowStockCount > 0 ? qsTr("Para vender · %1 en poco").arg(inventoryCtrl.lowStockCount) : qsTr("Para vender")
                    tone: Theme.areaColor("cafe")
                    kind: root.supplies ? "secondary" : "primary"
                    focusPolicy: Qt.NoFocus
                    onClicked: root.showArea("sale")
                    HelpTip { text: qsTr("Existencias de lo que se vende cerrado.") }
                }
                AppButton {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 100
                    keepIcon: true
                    iconName: "container"
                    text: inventoryCtrl.lowSupplyCount > 0 ? qsTr("Insumos · %1 en poco").arg(inventoryCtrl.lowSupplyCount) : qsTr("Insumos")
                    tone: Theme.section("insumos")
                    kind: root.supplies ? "primary" : "secondary"
                    focusPolicy: Qt.NoFocus
                    onClicked: root.showArea("supply")
                    HelpTip { text: qsTr("Existencias de lo que se usa para elaborar. Van aparte de las del mercado.") }
                }
            }

            AppTextField {
                tone: Theme.section("inventario")
                id: searchField
                Layout.fillWidth: true
                placeholderText: qsTr("Buscar producto o escanear código (F2)")
                selectByMouse: true
                onTextChanged: searchDebounce.restart()
                Keys.onDownPressed: list.forceActiveFocus()
                onAccepted: {
                    searchDebounce.stop()
                    inventoryCtrl.searchText = searchField.text
                    list.currentIndex = list.count > 0 ? 0 : -1
                    root.syncSelection()
                    if (list.count > 0)
                        list.forceActiveFocus()
                    else
                        searchField.selectAll()   // rechazado: el siguiente escaneo lo reemplaza
                }
                Keys.onEscapePressed: searchField.text = ""
                HelpTip { text: qsTr("Filtra por nombre o código; también se puede escanear. Enter o ↓ pasa a la lista.") }
            }

            AppCheckBox {
                tone: Theme.section("inventario")
                readonly property int lows: root.supplies ? inventoryCtrl.lowSupplyCount : inventoryCtrl.lowStockCount
                text: lows > 0 ? qsTr("Solo stock bajo (%1)").arg(lows) : qsTr("Solo stock bajo")
                focusPolicy: Qt.NoFocus
                checked: inventoryCtrl.lowStockOnly
                onToggled: {
                    inventoryCtrl.lowStockOnly = checked
                    list.currentIndex = list.count > 0 ? 0 : -1
                    root.syncSelection()
                }
                HelpTip { text: qsTr("Muestra solo los productos con stock igual o menor que su stock mínimo: los que hay que reponer.") }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: Theme.surface
                border.color: Theme.border
                radius: Theme.radius
                clip: true

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 1
                    spacing: 0

                    TableHeader {
                        section: "inventario"
                        Layout.fillWidth: true
                        height: 34
                        Row {
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 12
                            Label { width: Theme.col(80); height: parent.height; verticalAlignment: Text.AlignVCenter; text: qsTr("Código"); font.bold: true; color: Theme.textMuted }
                            Label { width: list.nameWidth; height: parent.height; verticalAlignment: Text.AlignVCenter; text: qsTr("Nombre"); font.bold: true; color: Theme.textMuted }
                            Label { width: Theme.col(100); height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Stock"); font.bold: true; color: Theme.textMuted }
                            Label { width: Theme.col(80); height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Mínimo"); font.bold: true; color: Theme.textMuted; HelpTip { text: qsTr("Stock mínimo del producto (se define en Productos). — significa sin alerta.") } }
                        }
                    }

                    ListView {
                        id: list
                        readonly property int nameWidth: Math.max(Theme.compact ? 70 : 120, width - 24 - Theme.col(80) - Theme.col(100) - Theme.col(80))
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: inventoryCtrl.products
                        currentIndex: -1
                        highlightMoveDuration: 0
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: ScrollBar { }

                        onCurrentIndexChanged: root.syncSelection()
                        Keys.forwardTo: [listCatcher]
                        ScanCatcher {
                            id: listCatcher
                            target: searchField
                        }
                        Keys.onReturnPressed: root.openPurchase()
                        Keys.onEnterPressed: root.openPurchase()
                        Keys.onEscapePressed: root.focusSearch()
                        Keys.onUpPressed: {
                            if (currentIndex <= 0)
                                root.focusSearch()
                            else
                                decrementCurrentIndex()
                        }

                        delegate: Rectangle {
                            width: list.width
                            height: Theme.rowHeight
                            color: ListView.isCurrentItem ? Theme.selected("inventario")
                                                          : (index % 2 ? Theme.surfaceAlt : Theme.surface)
                            Row {
                                anchors.fill: parent
                                anchors.leftMargin: 12
                                anchors.rightMargin: 12
                                Label { width: Theme.col(80); height: parent.height; verticalAlignment: Text.AlignVCenter; text: model.code; elide: Text.ElideRight }
                                Label { width: list.nameWidth; height: parent.height; verticalAlignment: Text.AlignVCenter; text: model.name; elide: Text.ElideRight }
                                Label {
                                    width: Theme.col(100); height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight
                                    text: model.stockText + " " + model.unit
                                    color: model.lowStock ? Theme.danger : Theme.text
                                    font.bold: true
                                }
                                Label {
                                    width: Theme.col(80); height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight
                                    text: model.minStockText === "0" ? "—" : model.minStockText
                                    color: Theme.textMuted
                                }
                            }
                            MouseArea {
                                anchors.fill: parent
                                onClicked: {
                                    list.currentIndex = index
                                    list.forceActiveFocus()
                                }
                                onDoubleClicked: {
                                    list.currentIndex = index
                                    root.openPurchase()
                                }
                            }
                        }

                        EmptyState {
                            parent: list
                            iconName: Theme.sectionIcon("inventario")
                            anchors.centerIn: parent
                            visible: list.count === 0
                            hint: inventoryCtrl.lowStockOnly ? qsTr("Ningún producto con stock bajo.")
                                                             : qsTr("Sin productos.")
                        }
                    }
                }
            }

            Label {
                text: qsTr("Enter/F5: entrada   F6: ajuste   Esc: volver a buscar")
                color: Theme.textMuted
                font.pixelSize: Theme.fontSmall
            }
        }

        // ---------- Detalle e historial ----------
        ColumnLayout {
            Layout.fillHeight: true
            Layout.fillWidth: true
            Layout.preferredWidth: Theme.compact ? 45 : 50
            spacing: Theme.spacing

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: detail.implicitHeight + 32
                color: Theme.surface
                border.color: Theme.border
                radius: Theme.radius

                ColumnLayout {
                    id: detail
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 8

                    Label {
                        Layout.fillWidth: true
                        visible: !root.hasSelection
                        elide: Text.ElideRight
                        text: qsTr("Elige un producto para ver sus movimientos.")
                        color: Theme.textMuted
                    }

                    RowLayout {
                        visible: root.hasSelection
                        Layout.fillWidth: true
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Label {
                                Layout.fillWidth: true
                                text: inventoryCtrl.selectedProduct.name || ""
                                font.pixelSize: Theme.fontSize + 3
                                font.bold: true
                                elide: Text.ElideRight
                            }
                            Label {
                                Layout.fillWidth: true
                                elide: Text.ElideRight
                                text: qsTr("Código %1 · Costo %2 · Mínimo %3")
                                      .arg(inventoryCtrl.selectedProduct.code || "")
                                      .arg(inventoryCtrl.selectedProduct.costText || "")
                                      .arg(inventoryCtrl.selectedProduct.minStockText || "")
                                color: Theme.textMuted
                            }
                        }
                        ColumnLayout {
                            spacing: 0
                            Label {
                                Layout.alignment: Qt.AlignRight
                                text: (inventoryCtrl.selectedProduct.stockNegative ? "-" : "")
                                      + (inventoryCtrl.selectedProduct.stockText || "") + " "
                                      + (inventoryCtrl.selectedProduct.unit || "")
                                font.pixelSize: 28
                                font.bold: true
                                color: inventoryCtrl.selectedProduct.lowStock || inventoryCtrl.selectedProduct.stockNegative
                                       ? Theme.danger : Theme.text
                            }
                            Label {
                                Layout.alignment: Qt.AlignRight
                                text: inventoryCtrl.selectedProduct.stockNegative ? qsTr("stock negativo")
                                      : (inventoryCtrl.selectedProduct.lowStock ? qsTr("stock bajo") : qsTr("en stock"))
                                color: inventoryCtrl.selectedProduct.lowStock || inventoryCtrl.selectedProduct.stockNegative
                                       ? Theme.danger : Theme.textMuted
                                font.pixelSize: Theme.fontSmall
                            }
                        }
                    }

                    Flow {
                        visible: root.hasSelection
                        Layout.fillWidth: true
                        spacing: 8
                        AppButton {
                            visible: root.market && !root.supplies && supplyCtrl.canTransfer
                            tone: Theme.areaColor(root.cafeArea ? "market" : "cafe")
                            iconName: root.cafeArea ? "sale" : "kitchen"
                            keepIcon: true
                            text: root.cafeArea ? qsTr("Pasar a Mercado") : qsTr("Pasar a Cafetería")
                            enabled: root.canTransfer
                            focusPolicy: Qt.NoFocus
                            onClicked: root.openTransfer()
                            HelpTip { text: root.cafeArea ? qsTr("Devuelve al Mercado lo que sobra en la Cafetería.")
                                                          : qsTr("Baja del Mercado y entra al mismo producto de la Cafetería (la nevera).") }
                        }
                        AppButton {
                            visible: root.market && !root.cafeArea
                            tone: Theme.section("insumos")
                            iconName: "kitchen"
                            keepIcon: true
                            text: qsTr("Pasar a elaboración")
                            enabled: root.hasSelection && inventoryCtrl.selectedProduct.stockMilli > 0
                            focusPolicy: Qt.NoFocus
                            onClicked: root.openMove()
                            HelpTip { text: qsTr("Baja del mercado y entra como insumo para la cocina.") }
                        }
                        PrimaryButton { tone: Theme.section("inventario"); text: qsTr("Entrada (F5)"); focusPolicy: Qt.NoFocus; onClicked: root.openPurchase(); HelpTip { text: qsTr("Registra mercancía que llega: suma al stock y puede actualizar el costo.") } }
                        AppButton { tone: Theme.section("inventario"); text: qsTr("Ajuste (F6)"); focusPolicy: Qt.NoFocus; onClicked: root.openAdjust(); HelpTip { text: qsTr("Corrige el stock con la cantidad real contada (merma, rotura, conteo físico…).") } }
                        AppButton { tone: Theme.section("inventario"); text: qsTr("Precios de compra"); focusPolicy: Qt.NoFocus; onClicked: priceHistoryDialog.openFor(inventoryCtrl.selectedProduct.id, inventoryCtrl.selectedProduct.name); HelpTip { text: qsTr("A cómo se ha comprado este producto, a quién y cuánto cambió el costo.") } }
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Label {
                    text: qsTr("Movimientos")
                    font.bold: true
                    font.pixelSize: Theme.fontSize + 1
                    Layout.fillWidth: true
                }
                AppCheckBox {
                    tone: Theme.section("inventario")
                    text: qsTr("Todos los productos")
                    focusPolicy: Qt.NoFocus
                    checked: inventoryCtrl.showAllMovements
                    onToggled: inventoryCtrl.showAllMovements = checked
                    HelpTip { text: qsTr("Muestra los movimientos de todos los productos, no solo del elegido.") }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: Theme.surface
                border.color: Theme.border
                radius: Theme.radius
                clip: true

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 1
                    spacing: 0

                    TableHeader {
                        section: "inventario"
                        Layout.fillWidth: true
                        height: 34
                        Row {
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 12
                            spacing: 8
                            Label { width: movList.dateWidth; height: parent.height; verticalAlignment: Text.AlignVCenter; text: qsTr("Fecha"); font.bold: true; color: Theme.textMuted }
                            Label { width: movList.typeWidth; height: parent.height; verticalAlignment: Text.AlignVCenter; text: qsTr("Tipo"); font.bold: true; color: Theme.textMuted }
                            Label { width: movList.qtyWidth; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Cantidad"); font.bold: true; color: Theme.textMuted }
                            Label { width: movList.balanceWidth; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Saldo"); font.bold: true; color: Theme.textMuted; HelpTip { text: qsTr("Stock que quedó después de cada movimiento.") } }
                            Label { visible: !movList.detailBelow; width: movList.detailWidth; height: parent.height; verticalAlignment: Text.AlignVCenter; text: qsTr("Detalle"); font.bold: true; color: Theme.textMuted }
                        }
                    }

                    ListView {
                        id: movList
                        readonly property int dateWidth: Theme.col(78)
                        readonly property int typeWidth: Theme.compact ? 100 : 94
                        readonly property int qtyWidth: Theme.col(64)
                        readonly property int balanceWidth: Theme.col(52)
                        readonly property int fixedWidth: dateWidth + typeWidth + qtyWidth + balanceWidth + 24
                        // En ventanas estrechas el detalle va debajo, a todo lo ancho.
                        readonly property bool detailBelow: width - fixedWidth - 32 < 170
                        readonly property int detailWidth: detailBelow ? width - 24 : width - fixedWidth - 32
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: inventoryCtrl.movements
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: ScrollBar { }

                        delegate: Rectangle {
                            id: movRow
                            readonly property string title: inventoryCtrl.showAllMovements ? model.productName
                                                                                           : (model.note !== "" ? model.note : "—")
                            readonly property string extra: {
                                var parts = []
                                if (inventoryCtrl.showAllMovements && model.note !== "")
                                    parts.push(model.note)
                                if (model.costText !== "")
                                    parts.push(qsTr("costo %1").arg(model.costText))
                                parts.push(model.userName)
                                return parts.join(" · ")
                            }
                            width: movList.width
                            height: Math.max(44, movList.detailBelow ? cells.height + detailText.height + 10
                                                                     : detailText.height + 8)
                            color: index % 2 ? Theme.surfaceAlt : Theme.surface
                            Row {
                                id: cells
                                x: 12
                                y: movList.detailBelow ? 4 : 0
                                height: movList.detailBelow ? 34 : parent.height
                                spacing: 8
                                Label { width: movList.dateWidth; height: parent.height; verticalAlignment: Text.AlignVCenter; text: model.dateText.replace(" ", "\n"); font.pixelSize: Theme.fontSmall }
                                Label { width: movList.typeWidth; height: parent.height; verticalAlignment: Text.AlignVCenter; text: model.typeText; elide: Text.ElideRight }
                                Label {
                                    width: movList.qtyWidth; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight
                                    text: model.qtyText
                                    color: model.isIncrease ? Theme.success : Theme.danger
                                    font.bold: true
                                }
                                Label { width: movList.balanceWidth; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: model.stockAfterText }
                            }
                            Column {
                                id: detailText
                                x: movList.detailBelow ? 12 : movList.fixedWidth - 12 + 32
                                y: movList.detailBelow ? cells.y + cells.height + 2 : Math.round((parent.height - height) / 2)
                                width: movList.detailWidth
                                Label {
                                    width: parent.width
                                    wrapMode: Text.Wrap
                                    maximumLineCount: 2
                                    elide: Text.ElideRight
                                    text: movRow.title
                                }
                                Label {
                                    width: parent.width
                                    wrapMode: Text.Wrap
                                    maximumLineCount: 2
                                    elide: Text.ElideRight
                                    font.pixelSize: Theme.fontSmall
                                    color: Theme.textMuted
                                    text: movRow.extra
                                }
                            }
                            HelpTip { text: movRow.title === "—" ? movRow.extra : movRow.title + "\n" + movRow.extra }
                        }

                        EmptyState {
                            parent: movList
                            iconName: Theme.sectionIcon("inventario")
                            anchors.centerIn: parent
                            visible: movList.count === 0
                            hint: qsTr("Sin movimientos.")
                        }
                    }
                }
            }
        }
    }

    PurchaseDialog {
        id: purchaseDialog
        onDone: {
            root.restoreSelection(purchaseDialog.product.id)
            root.notify(qsTr("Entrada registrada."), false)
        }
        onClosed: list.forceActiveFocus()
    }

    MoveToSupplyDialog {
        id: moveDialog
        onDone: {
            root.restoreSelection(inventoryCtrl.selectedProductId)
            root.notify(lastSummary, false)
        }
        onClosed: list.forceActiveFocus()
    }

    TransferDialog {
        id: transferDialog
        onDone: {
            root.restoreSelection(inventoryCtrl.selectedProductId)
            root.notify(lastSummary, false)
        }
        onClosed: list.forceActiveFocus()
    }

    PriceHistoryDialog {
        id: priceHistoryDialog
        onClosed: list.forceActiveFocus()
    }

    AdjustDialog {
        id: adjustDialog
        onDone: {
            root.restoreSelection(adjustDialog.product.id)
            root.notify(qsTr("Ajuste aplicado."), false)
        }
        onClosed: list.forceActiveFocus()
    }
}
