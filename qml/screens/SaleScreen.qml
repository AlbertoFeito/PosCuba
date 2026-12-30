import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

Item {
    id: root

    readonly property bool dialogOpen: paymentDialog.visible || quantityDialog.visible || discountDialog.visible
                                       || cancelDialog.visible || openCashDialog.visible || recentDialog.visible
                                       || transferDialog.visible
    readonly property bool interactive: visible && !dialogOpen && saleCtrl.hasOpenSession
    property string lastSaleText: ""

    // Edicion Mercado: menu de botones a la izquierda y pedido a la derecha.
    readonly property bool market: app.marketEdition === true
    readonly property color tone: Theme.section("venta")
    // Area abierta: botones, buscador y lector. La cuenta es una sola.
    readonly property bool cafe: market && areaCtrl.area === "cafe"
    // Aqui/llevar, nota y envase solo cuando hay comida en la cuenta.
    readonly property bool hasOrder: market && saleCtrl.hasPrepared
    onHasOrderChanged: if (!hasOrder && visible && noteField.activeFocus) focusSearch()
    readonly property var marketSettings: marketCtrl.settings
    readonly property int containerId: market && marketSettings.containerProductId ? marketSettings.containerProductId : 0

    // El aviso de la ultima venta se borra al cambiar de sesion (cerrar sesion, restaurar
    // un respaldo) o al abrir/cerrar caja: si no, mostraria una venta que ya no aplica.
    readonly property bool sessionKey: app.loggedIn
    readonly property bool cashKey: saleCtrl.hasOpenSession
    onSessionKeyChanged: lastSaleText = ""
    onCashKeyChanged: lastSaleText = ""

    function notify(message, isError) {
        var w = ApplicationWindow.window
        if (w && w.showToast)
            w.showToast(message, isError)
    }

    function focusSearch() {
        searchField.forceActiveFocus()
    }

    function clearSearch() {
        searchDebounce.stop()
        searchField.text = ""
        saleCtrl.searchText = ""
    }

    // Tras un rechazo el texto queda seleccionado: el siguiente escaneo lo reemplaza.
    function reject(message) {
        notify(message, true)
        searchField.selectAll()
    }

    function afterAdd(r) {
        if (r.ok) {
            lastSaleText = ""
            cartList.currentIndex = r.row
            cartList.positionViewAtIndex(r.row, ListView.Contain)
            clearSearch()
            focusSearch()
        } else {
            focusSearch()
            reject(r.error)
        }
    }

    function addFromSearch() {
        searchDebounce.stop()
        var text = searchField.text.trim()
        if (text === "")
            return
        var r = saleCtrl.addByCode(text)
        if (r.ok || !r.notFound) {
            afterAdd(r)
            return
        }
        // Sin coincidencia exacta: buscar por nombre.
        saleCtrl.searchText = text.indexOf("*") > 0 ? text.substring(text.indexOf("*") + 1) : text
        if (resultsList.count === 1) {
            afterAdd(saleCtrl.addProduct(saleCtrl.searchResults.idAt(0), quantityPrefix()))
        } else if (resultsList.count > 1) {
            resultsList.currentIndex = 0
            resultsList.forceActiveFocus()
        } else {
            reject(qsTr("No se encontró «%1».").arg(text))
        }
    }

    // "3*arroz" -> "3"
    function quantityPrefix() {
        var t = searchField.text
        var star = t.indexOf("*")
        return star > 0 ? t.substring(0, star).trim() : "1"
    }

    function addResult(row) {
        afterAdd(saleCtrl.addProduct(saleCtrl.searchResults.idAt(row), quantityPrefix()))
    }

    function editQty() {
        if (cartList.currentIndex < 0 || cartList.currentItem === null)
            return
        quantityDialog.openFor(cartList.currentIndex, cartList.currentItem.lineName, cartList.currentItem.lineUnit)
    }

    function removeCurrent() {
        if (cartList.currentIndex < 0)
            return
        var row = cartList.currentIndex
        saleCtrl.removeLine(row)
        cartList.currentIndex = Math.min(row, cartList.count - 1)
    }

    function pay() {
        if (saleCtrl.itemCount === 0) {
            notify(qsTr("Agrega productos antes de cobrar."), true)
            return
        }
        paymentDialog.openNew()
    }

    function showArea(area) {
        areaCtrl.area = area
        menuGrid.positionViewAtBeginning()
        focusSearch()
    }

    function toggleService() {
        saleCtrl.service = saleCtrl.service === "here" ? "takeaway" : "here"
    }

    function addFromMenu(productId) {
        afterAdd(saleCtrl.addProduct(productId, quantityPrefix()))
    }

    function addContainer() {
        afterAdd(saleCtrl.addContainer(containerId))
    }

    function cancelOrClear() {
        if (noteField.activeFocus) {
            focusSearch()
        } else if (searchField.text !== "" || resultsList.activeFocus) {
            clearSearch()
            focusSearch()
        } else if (saleCtrl.itemCount > 0) {
            cancelDialog.open()
        }
    }

    onVisibleChanged: if (visible) focusSearch()

    // connect(): "function onX()" en Connections no existe en Qt 5.14.
    Component.onCompleted: saleCtrl.containerRemoved.connect(function() {
        root.notify(qsTr("Se quitó el envase: ya no hay comida para llevar."), false)
    })

    // La nota se puede vaciar o recortar desde el controlador.
    readonly property string orderNote: saleCtrl.orderNote
    onOrderNoteChanged: if (noteField.text !== orderNote) noteField.text = orderNote

    Shortcut { sequence: "F2"; enabled: root.interactive; onActivated: root.focusSearch() }
    Shortcut { sequence: "F3"; enabled: root.interactive; onActivated: root.editQty() }
    readonly property string f5Area: !areaCtrl.canSwitch ? "" : Theme.compact ? qsTr("F5 área · ") : qsTr("F5 cambiar de área · ")
    Shortcut { sequence: "F5"; enabled: root.interactive && root.market && areaCtrl.canSwitch; onActivated: root.showArea(root.cafe ? "market" : "cafe") }
    Shortcut { sequence: "F6"; enabled: root.interactive && root.hasOrder; onActivated: root.toggleService() }
    Shortcut { sequence: "F4"; enabled: root.interactive; onActivated: root.pay() }
    Shortcut { sequence: "F7"; enabled: root.interactive && saleCtrl.itemCount > 0; onActivated: discountDialog.openNew() }
    Shortcut { sequence: "Esc"; enabled: root.interactive; onActivated: root.cancelOrClear() }
    Shortcut { sequence: "Ctrl+Delete"; enabled: root.interactive; onActivated: root.removeCurrent() }
    Shortcut { sequence: "Ctrl+Up"; enabled: root.interactive; onActivated: cartList.decrementCurrentIndex() }
    Shortcut { sequence: "Ctrl+Down"; enabled: root.interactive; onActivated: cartList.incrementCurrentIndex() }
    Shortcut { sequence: "F10"; enabled: root.interactive; onActivated: recentDialog.openNew() }
    Shortcut { sequence: "F8"; enabled: root.visible && !root.dialogOpen && !saleCtrl.hasOpenSession; onActivated: openCashDialog.openNew() }

    Timer {
        id: searchDebounce
        interval: 180
        onTriggered: {
            var t = searchField.text
            var star = t.indexOf("*")
            saleCtrl.searchText = star > 0 ? t.substring(star + 1) : t
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 20

        // ---------------- Carrito ----------------
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredWidth: 618
            spacing: Theme.spacing

            // Que area se esta vendiendo.
            Rectangle {
                visible: root.market
                Layout.fillWidth: true
                Layout.preferredHeight: 46
                radius: Theme.radius
                color: Theme.tint(root.tone, Theme.dark ? 0.20 : 0.16)
                border.color: root.tone
                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: Theme.sp2
                    anchors.rightMargin: Theme.sp2
                    spacing: Theme.sp2
                    IconTile { name: root.cafe ? "kitchen" : "sale"; tone: root.tone; size: 32 }
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Venta · %1").arg(Theme.areaName(Theme.area))
                        font.pixelSize: Theme.fontLarge
                        font.bold: true
                        color: root.tone
                        elide: Text.ElideRight
                    }
                    AppButton {
                        visible: root.cafe && supplyCtrl.canTransfer
                        tone: Theme.areaColor("market")
                        keepIcon: true
                        iconName: "sale"
                        text: qsTr("Traer del Mercado")
                        focusPolicy: Qt.NoFocus
                        onClicked: transferDialog.openPick("market")
                        HelpTip { text: qsTr("Pasa latas u otro producto cerrado del Mercado a la Cafetería (a la nevera).") }
                    }
                    HelpButton { topic: "venta" }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.sp2
                AppTextField {
                    tone: Theme.section("venta")
                    id: searchField
                    Layout.fillWidth: true
                    implicitHeight: 50
                    font.pixelSize: Theme.fontSize + 4
                    enabled: saleCtrl.hasOpenSession
                    placeholderText: root.market && Theme.compact ? qsTr("Código o nombre (F2)") : qsTr("Escanea o escribe código o nombre (F2) · 3*código para cantidad")
                    selectByMouse: true
                    // "+" o "-" escritos con el buscador vacio ajustan la cantidad de la linea seleccionada.
                    // (Se detecta por el texto y no con Keys.onPressed para no depender del parametro
                    // "event", desaconsejado en Qt 6 y sin sintaxis alternativa en Qt 5.14.)
                    onTextChanged: {
                        if ((text === "+" || text === "-") && cartList.currentIndex >= 0) {
                            var r = saleCtrl.changeQty(cartList.currentIndex, text === "+" ? 1 : -1)
                            if (!r.ok && r.error !== "")
                                root.notify(r.error, true)
                            text = ""
                        } else if (text !== "") {
                            searchDebounce.restart()
                        } else {
                            saleCtrl.searchText = ""
                        }
                    }
                    onAccepted: root.addFromSearch()
                    Keys.onDeletePressed: {
                        if (text === "")
                            root.removeCurrent()
                        else if (selectedText !== "")
                            remove(selectionStart, selectionEnd)
                        else
                            remove(cursorPosition, cursorPosition + 1)
                    }
                    Keys.onDownPressed: {
                        if (resultsList.count > 0) {
                            resultsList.currentIndex = 0
                            resultsList.forceActiveFocus()
                        } else {
                            cartList.incrementCurrentIndex()
                        }
                    }
                    Keys.onUpPressed: cartList.decrementCurrentIndex()

                    Popup {
                        id: resultsPopup
                        y: searchField.height + 2
                        width: searchField.width
                        height: Math.min(resultsList.contentHeight + 2, 360)
                        padding: 1
                        visible: searchField.text !== "" && resultsList.count > 0 && root.interactive
                        closePolicy: Popup.NoAutoClose
                        focus: false

                        background: Rectangle {
                            color: Theme.surface
                            border.color: Theme.section("venta")
                            radius: Theme.radius
                        }

                        ListView {
                            id: resultsList
                            anchors.fill: parent
                            clip: true
                            model: saleCtrl.searchResults
                            highlightMoveDuration: 0
                            boundsBehavior: Flickable.StopAtBounds
                            // Un escaneo con la lista enfocada va al buscador.
                            Keys.forwardTo: [resultsCatcher]
                            ScanCatcher {
                                id: resultsCatcher
                                target: searchField
                            }
                            // Los agotados no se eligen.
                            Keys.onReturnPressed: if (currentItem && !currentItem.isSoldOut) root.addResult(currentIndex)
                            Keys.onEnterPressed: if (currentItem && !currentItem.isSoldOut) root.addResult(currentIndex)
                            Keys.onUpPressed: {
                                if (currentIndex <= 0) root.focusSearch()
                                else decrementCurrentIndex()
                            }

                            delegate: Rectangle {
                                readonly property bool isSoldOut: model.soldOut
                                width: resultsList.width
                                height: 42
                                opacity: model.soldOut ? 0.5 : 1
                                color: ListView.isCurrentItem && resultsList.activeFocus ? Theme.selected("venta")
                                       : (mouse.containsMouse ? Theme.surfaceAlt : "transparent")
                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 12
                                    anchors.rightMargin: 12
                                    Label { text: model.code; color: Theme.textMuted; Layout.preferredWidth: 90; elide: Text.ElideRight }
                                    Label { text: model.name; Layout.fillWidth: true; elide: Text.ElideRight }
                                    Label {
                                        text: model.soldOut ? qsTr("Agotado")
                                              : !root.market ? qsTr("stock %1").arg(model.stockText)
                                              : model.stockText === "1" ? qsTr("1 queda") : qsTr("%1 quedan").arg(model.stockText)
                                        color: model.soldOut ? Theme.textMuted : model.lowStock ? Theme.danger : Theme.textMuted
                                        font.pixelSize: Theme.fontSmall
                                    }
                                    Label { text: model.priceText; font.bold: true; Layout.preferredWidth: 90; horizontalAlignment: Text.AlignRight }
                                }
                                MouseArea {
                                    id: mouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: model.soldOut ? Qt.ArrowCursor : Qt.PointingHandCursor
                                    onClicked: if (!model.soldOut) root.addResult(index)
                                }
                            }
                        }
                    }
                    HelpTip { text: qsTr("Escanea el código de barras o escribe el código y pulsa Enter. Si escribes parte del nombre aparece una lista: ↓ para elegir, Enter para agregar. Para varias unidades: 3*código. Con el buscador vacío, + y − cambian la cantidad de la línea elegida y Supr la quita.") }
                }
            }

            // ---- Categorias del menu ----
            ListView {
                id: chips
                visible: root.market
                Layout.fillWidth: true
                Layout.preferredHeight: 42
                orientation: ListView.Horizontal
                spacing: Theme.sp2
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                model: root.market ? marketCtrl.menuCategories : []
                ScrollBar.horizontal: ScrollBar { }

                delegate: AppButton {
                    id: chip
                    readonly property color chipTone: modelData.id ? Theme.category(modelData.id) : root.tone
                    height: 38
                    tone: chipTone
                    text: modelData.name + "  " + modelData.count
                    highlighted: marketCtrl.menuCategory === modelData.id
                    focusPolicy: Qt.NoFocus
                    onClicked: { marketCtrl.menuCategory = modelData.id; root.focusSearch() }
                    Rectangle {
                        x: Theme.radius
                        y: parent.height - 4
                        width: parent.width - 2 * Theme.radius
                        height: 3
                        color: chip.chipTone
                    }
                }
            }

            // ---- Carrito (Tienda) o menu de botones (Mercado) ----
            Item {
                id: shopCartSlot
                Layout.fillWidth: true
                Layout.fillHeight: true

                GridView {
                    id: menuGrid
                    anchors.fill: parent
                    visible: root.market
                    clip: true
                    readonly property int columns: Math.max(1, Math.floor(width / (Theme.compact ? 156 : 180)))
                    cellWidth: Math.floor(width / columns)
                    cellHeight: Math.min(120, Math.max(100, Math.round(cellWidth / Theme.phi)))
                    model: root.market ? marketCtrl.menu : null
                    boundsBehavior: Flickable.StopAtBounds
                    keyNavigationEnabled: false
                    ScrollBar.vertical: ScrollBar { }

                    delegate: Item {
                        width: menuGrid.cellWidth
                        height: menuGrid.cellHeight
                        MenuTile {
                            anchors.fill: parent
                            anchors.rightMargin: Theme.sp2
                            anchors.bottomMargin: Theme.sp2
                            name: model.name
                            priceText: model.priceText
                            portionsText: model.stockText
                            kindIcon: !root.cafe ? "" : model.prepared ? "kitchen" : "container"
                            soldOut: model.soldOut
                            low: model.low
                            tone: Theme.category(model.colorIndex)
                            onClicked: root.addFromMenu(model.productId)
                        }
                    }
                }

                EmptyState {
                    anchors.centerIn: parent
                    visible: root.market && menuGrid.count === 0
                    iconName: Theme.sectionIcon(root.cafe ? "elaboracion" : "venta")
                    title: root.cafe ? qsTr("No hay nada en Cafetería.") : qsTr("No hay botones en Mercado.")
                    hint: !app.isAdmin
                          ? qsTr("Pide a un administrador que añada productos. Mientras tanto, usa el buscador.")
                          : root.cafe ? qsTr("Crea los productos en Menú (Ctrl+2).")
                                      : qsTr("Entra en Productos (Ctrl+2), abre un producto y marca «Mostrar como botón en Venta».")
                }
            }

            Label {
                Layout.fillWidth: true
                text: root.market && Theme.compact ? (root.hasOrder ? (root.f5Area + qsTr("F6 aquí/llevar · F4 cobrar · Esc cancelar"))
                                                                     : qsTr("F2 buscar · ") + root.f5Area + qsTr("F4 cobrar · Esc cancelar"))
                      : root.market ? (root.hasOrder
                            ? qsTr("F2 buscar · ") + root.f5Area + qsTr("F6 aquí/llevar · F3 cantidad · F4 cobrar · F10 reimprimir · Esc cancelar")
                            : qsTr("F2 buscar · ") + root.f5Area + qsTr("+/− ajustar · F3 cantidad · F4 cobrar · F10 reimprimir · Esc cancelar"))
                                  : Theme.compact ? qsTr("F3 cantidad · Supr quitar · F7 descuento · F4 cobrar · Esc cancelar")
                                  : qsTr("F3 cantidad · +/− ajustar · Supr quitar · F7 descuento · F4 cobrar · F10 reimprimir · Esc cancelar")
                color: Theme.textMuted
                font.pixelSize: Theme.fontSmall
                elide: Text.ElideRight
                HelpTip { text: qsTr("Atajos de teclado de esta pantalla. La lista completa está en el manual (F1) → Atajos de teclado.") }
            }
        }

        // ---------------- Totales ----------------
        Rectangle {
            Layout.fillHeight: true
            Layout.fillWidth: true
            Layout.preferredWidth: 382
            color: Theme.surface
            border.color: Theme.border
            radius: Theme.radius

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: root.market ? Theme.sp3 : 18
                spacing: root.market ? Theme.sp2 : 10

                // Mercado: donde se come, carrito, nota y envase
                RowLayout {
                    visible: root.hasOrder
                    Layout.fillWidth: true
                    spacing: Theme.sp2
                    AppButton {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 100
                        implicitHeight: 52
                        keepIcon: true
                        iconName: "here"
                        text: qsTr("Para aquí")
                        font.pixelSize: Theme.fontSize + 2
                        tone: Theme.areaColor("cafe")
                        kind: saleCtrl.service === "here" ? "primary" : "secondary"
                        focusPolicy: Qt.NoFocus
                        onClicked: { saleCtrl.service = "here"; root.focusSearch() }
                        HelpTip { text: qsTr("El pedido se come en el local (F6 cambia entre aquí y llevar).") }
                    }
                    AppButton {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 100
                        implicitHeight: 52
                        keepIcon: true
                        iconName: "takeaway"
                        text: qsTr("Para llevar")
                        font.pixelSize: Theme.fontSize + 2
                        tone: Theme.areaColor("cafe")
                        kind: saleCtrl.service === "takeaway" ? "primary" : "secondary"
                        focusPolicy: Qt.NoFocus
                        onClicked: { saleCtrl.service = "takeaway"; root.focusSearch() }
                        HelpTip { text: qsTr("El pedido se lleva (F6 cambia entre aquí y llevar).") }
                    }
                }

                Item {
                    id: marketCartSlot
                    visible: root.market
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.minimumHeight: 100
                }

                AppTextField {
                    id: noteField
                    tone: root.tone
                    visible: root.hasOrder
                    Layout.fillWidth: true
                    maximumLength: 80
                    selectByMouse: true
                    placeholderText: qsTr("Nota para cocina (opcional)")
                    onTextEdited: saleCtrl.orderNote = text
                    onAccepted: root.focusSearch()
                    HelpTip { text: qsTr("Sale en la comanda y en Pedidos: «sin cebolla», «bien tostado»… Hasta 80 letras.") }
                }

                RowLayout {
                    visible: root.market
                    Layout.fillWidth: true
                    spacing: Theme.sp2
                    AppButton {
                        tone: root.tone
                        visible: root.containerId > 0 && root.hasOrder
                        Layout.fillWidth: true
                        iconName: "container"
                        text: qsTr("Envase")
                        enabled: saleCtrl.hasOpenSession
                        focusPolicy: Qt.NoFocus
                        onClicked: root.addContainer()
                        HelpTip { text: qsTr("Añade 1 %1 (%2) al pedido. Se cobra como cualquier producto.").arg(root.marketSettings.containerName || "").arg(root.marketSettings.containerPriceText || "") }
                    }
                    AppButton {
                        tone: root.tone
                        Layout.fillWidth: true
                        iconName: "quantity"
                        text: qsTr("Cantidad")
                        enabled: cartList.currentIndex >= 0
                        focusPolicy: Qt.NoFocus
                        onClicked: root.editQty()
                        HelpTip { text: qsTr("Cambia la cantidad de la línea elegida (F3).") }
                    }
                    AppButton {
                        tone: root.tone
                        Layout.fillWidth: true
                        iconName: "discount"
                        text: qsTr("Descuento")
                        enabled: saleCtrl.itemCount > 0
                        focusPolicy: Qt.NoFocus
                        onClicked: discountDialog.openNew()
                        HelpTip { text: qsTr("Descuento a toda la venta (F7).") }
                    }
                }

                RowLayout {
                    visible: !root.market
                    Layout.fillWidth: true
                    IconTile { name: "sale"; tone: Theme.section("venta"); size: 34 }
                    Label { text: qsTr("Venta"); font.pixelSize: Theme.fontLarge; font.bold: true; Layout.fillWidth: true }
                    HelpButton { topic: "venta" }
                }
                Label { visible: !root.market; text: qsTr("%n línea(s)", "", saleCtrl.itemCount); color: Theme.textMuted }

                Rectangle { Layout.fillWidth: true; height: 1; color: Theme.border }

                RowLayout {
                    Layout.fillWidth: true
                    Label { text: qsTr("Subtotal"); Layout.fillWidth: true }
                    Label { text: saleCtrl.subtotalText }
                }
                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: saleCtrl.discountLabel !== "" ? qsTr("Descuento (%1)").arg(saleCtrl.discountLabel) : qsTr("Descuento")
                        Layout.fillWidth: true
                        HelpTip { text: qsTr("Descuento aplicado a toda la venta (F7 para cambiarlo).") }
                    }
                    Label { text: saleCtrl.discountText === "0.00" ? "0.00" : "−" + saleCtrl.discountText; color: saleCtrl.discountText === "0.00" ? Theme.textMuted : Theme.success }
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: Theme.border }

                Label { visible: !root.market; text: qsTr("TOTAL"); color: Theme.textMuted; font.bold: true; HelpTip { text: qsTr("Total a cobrar en la moneda base, después del descuento.") } }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.sp2
                    Label {
                        visible: root.market
                        text: qsTr("TOTAL %1").arg(saleCtrl.baseCurrency)
                        color: Theme.textMuted
                        font.bold: true
                        HelpTip { text: qsTr("Total a cobrar en la moneda base, después del descuento.") }
                    }
                    Label {
                        Layout.fillWidth: true
                        Layout.minimumWidth: 80
                        horizontalAlignment: Text.AlignRight
                        text: saleCtrl.totalText
                        font.pixelSize: root.market ? Theme.fontTotal : Theme.fontTotal + 5
                        color: Theme.areaColor("market")   // la cuenta es una sola: no cambia con el area
                        font.bold: true
                        fontSizeMode: Text.HorizontalFit
                        minimumPixelSize: 24
                    }
                }
                Label {
                    visible: !root.market
                    Layout.alignment: Qt.AlignRight
                    text: saleCtrl.baseCurrency
                    color: Theme.textMuted
                }

                Item { visible: !root.market; Layout.fillHeight: true }

                RowLayout {
                    visible: root.market
                    Layout.fillWidth: true
                    spacing: Theme.sp2
                    AppButton {
                        kind: "dangerOutline"
                        implicitHeight: 56
                        text: qsTr("Cancelar")
                        enabled: saleCtrl.itemCount > 0
                        focusPolicy: Qt.NoFocus
                        onClicked: cancelDialog.open()
                        HelpTip { text: qsTr("Cancelar venta: vacía el carrito sin registrar nada (Esc). Pide confirmación.") }
                    }
                    PrimaryButton {
                        tone: Theme.areaColor("market")
                        keepIcon: true
                        iconName: "pay"
                        Layout.fillWidth: true
                        implicitHeight: 56
                        font.pixelSize: Theme.fontSize + 5
                        text: qsTr("Cobrar (F4)")
                        enabled: saleCtrl.itemCount > 0 && saleCtrl.hasOpenSession
                        focusPolicy: Qt.NoFocus
                        onClicked: root.pay()
                        HelpTip { text: qsTr("Abre la ventana de cobro: efectivo en cualquier moneda aceptada, transferencia o mixto. Calcula el vuelto.") }
                    }
                }

                PrimaryButton {
                    visible: !root.market
                    tone: Theme.section("venta")
                    iconName: "pay"
                    Layout.fillWidth: true
                    implicitHeight: 56
                    font.pixelSize: Theme.fontSize + 4
                    text: qsTr("Cobrar (F4)")
                    enabled: saleCtrl.itemCount > 0 && saleCtrl.hasOpenSession
                    focusPolicy: Qt.NoFocus
                    onClicked: root.pay()
                    HelpTip { text: qsTr("Abre la ventana de cobro: efectivo en cualquier moneda aceptada, transferencia o mixto. Calcula el vuelto.") }
                }
                RowLayout {
                    visible: !root.market
                    Layout.fillWidth: true
                    AppButton {
                        tone: Theme.section("venta")
                        iconName: "quantity"
                        Layout.fillWidth: true
                        text: qsTr("Cantidad (F3)")
                        enabled: cartList.currentIndex >= 0
                        focusPolicy: Qt.NoFocus
                        onClicked: root.editQty()
                        HelpTip { text: qsTr("Cambia la cantidad de la línea elegida. Acepta decimales para productos por peso (1.5 lb).") }
                    }
                    AppButton {
                        tone: Theme.section("venta")
                        iconName: "discount"
                        Layout.fillWidth: true
                        text: qsTr("Descuento (F7)")
                        enabled: saleCtrl.itemCount > 0
                        focusPolicy: Qt.NoFocus
                        onClicked: discountDialog.openNew()
                        HelpTip { text: qsTr("Descuento a toda la venta, como importe fijo o como porcentaje del subtotal.") }
                    }
                }
                RowLayout {
                    visible: !root.market
                    Layout.fillWidth: true
                    AppButton {
                        tone: Theme.section("venta")
                        kind: "dangerOutline"
                        iconName: "trash"
                        Layout.fillWidth: true
                        text: qsTr("Quitar línea")
                        enabled: cartList.currentIndex >= 0
                        focusPolicy: Qt.NoFocus
                        onClicked: root.removeCurrent()
                        HelpTip { text: qsTr("Quita del carrito la línea elegida (también con Supr si el buscador está vacío).") }
                    }
                    AppButton {
                        tone: Theme.section("venta")
                        kind: "dangerOutline"
                        iconName: "trash"
                        Layout.fillWidth: true
                        text: qsTr("Cancelar venta")
                        enabled: saleCtrl.itemCount > 0
                        focusPolicy: Qt.NoFocus
                        onClicked: cancelDialog.open()
                        HelpTip { text: qsTr("Vacía el carrito sin registrar nada. Pide confirmación.") }
                    }
                }
            }
        }
    }

    CartList {
        id: cartList
        parent: root.market ? marketCartSlot : shopCartSlot
        anchors.fill: parent
        compactRows: root.market
        lastSaleText: root.lastSaleText
        onLineClicked: root.focusSearch()
        onLineDoubleClicked: root.editQty()
        onRejected: root.notify(message, true)
    }

    // Caja cerrada: bloquea la venta
    Rectangle {
        anchors.fill: parent
        visible: app.dbReady && !saleCtrl.hasOpenSession
        color: Qt.rgba(Theme.bg.r, Theme.bg.g, Theme.bg.b, 0.92)

        MouseArea { anchors.fill: parent }

        ColumnLayout {
            anchors.centerIn: parent
            spacing: 16
            Label {
                Layout.alignment: Qt.AlignHCenter
                text: qsTr("La caja está cerrada")
                font.pixelSize: Theme.fontLarge + 4
                font.bold: true
            }
            Label {
                Layout.alignment: Qt.AlignHCenter
                text: qsTr("Abre la caja con el fondo inicial para empezar a vender.")
                color: Theme.textMuted
            }
            PrimaryButton {
                tone: Theme.section("venta")
                iconName: "unlock"
                Layout.alignment: Qt.AlignHCenter
                implicitHeight: 48
                text: qsTr("Abrir caja (F8)")
                onClicked: openCashDialog.openNew()
                HelpTip { text: qsTr("Hay que abrir la caja con el efectivo inicial de la gaveta antes de vender.") }
            }
        }
    }

    PaymentDialog {
        id: paymentDialog
        onCompleted: {
            var change = paymentDialog.lastHasChange ? paymentDialog.lastChangeText : ""
            var toastText
            if (paymentDialog.lastHasOrder) {
                var head = qsTr("Pedido %1 · %2").arg(paymentDialog.lastOrderNumber)
                        .arg(paymentDialog.lastService === "takeaway" ? qsTr("Para llevar") : qsTr("Para aquí"))
                root.lastSaleText = change !== "" ? head + "\n" + qsTr("Vuelto: %1").arg(change) : head
                toastText = change !== "" ? head + " · " + qsTr("Vuelto: %1").arg(change) : head
            } else {
                root.lastSaleText = change !== ""
                        ? qsTr("Venta #%1 · Vuelto: %2").arg(paymentDialog.lastNumber).arg(change)
                        : qsTr("Venta #%1 registrada").arg(paymentDialog.lastNumber)
                toastText = root.lastSaleText
            }
            // La venta ya esta guardada: un fallo de impresion solo se avisa.
            var errors = []
            if (paymentDialog.printRequested) {
                var pr = ticketCtrl.emitSale(paymentDialog.lastSaleId)
                if (!pr.ok)
                    errors.push(qsTr("Venta guardada, pero no se generó el ticket: %1").arg(pr.error))
            }
            // Con salida PDF no se genera comanda sola: se trabaja con la pantalla Pedidos.
            if (paymentDialog.lastHasOrder && root.marketSettings.kitchenTicket && !ticketCtrl.usesPdf) {
                var kr = ticketCtrl.emitKitchen(paymentDialog.lastOrderId)
                if (!kr.ok)
                    errors.push(qsTr("Venta guardada, pero no salió la comanda: %1").arg(kr.error))
            }
            if (errors.length > 0)
                root.notify(errors.join("\n"), true)
            else
                root.notify(toastText, false)
        }
        onClosed: root.focusSearch()
    }

    TransferDialog {
        id: transferDialog
        onDone: root.notify(lastSummary, false)
        onClosed: root.focusSearch()
    }

    RecentSalesDialog {
        id: recentDialog
        onClosed: root.focusSearch()
    }

    QuantityDialog {
        id: quantityDialog
        onClosed: root.focusSearch()
    }

    DiscountDialog {
        id: discountDialog
        onClosed: root.focusSearch()
    }

    OpenCashDialog {
        id: openCashDialog
        onCashOpened: root.notify(qsTr("Caja abierta."), false)
        onClosed: root.focusSearch()
    }

    AppDialog {
        section: "venta"
        id: cancelDialog
        onAboutToShow: help.enter("venta")
        onAboutToHide: help.leave("venta")
        title: qsTr("Cancelar venta")
        modal: true
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: 400
        onOpened: cancelYes.forceActiveFocus()
        onClosed: root.focusSearch()

        ColumnLayout {
            anchors.fill: parent
            spacing: Theme.spacing
            Label { text: qsTr("¿Vaciar el carrito y cancelar esta venta?") }
            RowLayout {
                Layout.alignment: Qt.AlignRight
                AppButton { tone: Theme.section("venta"); text: qsTr("No (Esc)"); onClicked: cancelDialog.close() }
                PrimaryButton {
                    kind: "danger"
                    tone: Theme.section("venta")
                    id: cancelYes
                    text: qsTr("Sí, cancelar (Enter)")
                    onClicked: { saleCtrl.clearCart(); cancelDialog.close() }
                    Keys.onReturnPressed: { saleCtrl.clearCart(); cancelDialog.close() }
                    Keys.onEnterPressed: { saleCtrl.clearCart(); cancelDialog.close() }
                }
            }
        }
    }
}
