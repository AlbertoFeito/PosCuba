import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

// Compra a un proveedor: varias lineas, pago ahora (todo, parte o nada).
AppDialog {
    section: "compras"
    id: dlg
    scanSafe: true
    onAboutToShow: help.enter("compras")
    onAboutToHide: help.leave("compras")

    property int supplierId: 0
    property var supplierInfo: ({})
    property var supplierResults: []
    property var productResults: []
    property string productQuery: ""     // texto al que corresponden productResults
    property var totals: ({ "valid": true, "total": 0, "totalText": "0.00" })
    property string errorText: ""
    property var savedInfo: ({})
    readonly property bool market: app.marketEdition === true
    property string destination: "market"  // "market" | "cafe" | "supply"
    readonly property real paidCents: payField.text.trim() === "" ? 0 : fmt.parseMoney(payField.text)
    signal saved()

    function openNew() {
        supplierId = 0
        supplierInfo = ({})
        supplierField.text = ""
        supplierResults = []
        invoiceField.text = ""
        dateField.text = Qt.formatDate(new Date(), "dd/MM/yyyy")
        noteField.text = ""
        lines.clear()
        destination = market ? areaCtrl.area : "market"
        productField.text = ""
        productResults = []
        payField.text = ""
        if (cashCtrl.isOpen)
            tillRadio.checked = true
        else
            transferRadio.checked = true
        errorText = ""
        recalc()
        open()
    }

    function requestClose() {
        if (lines.count > 0)
            confirmDiscard.open()
        else
            close()
    }

    // ---------- Proveedor ----------
    function chooseSupplier(id) {
        var s = purchaseCtrl.supplier(id)
        if (!s.ok)
            return
        supplierId = id
        supplierInfo = s
        supplierField.text = s.name
        supplierResults = []
        errorText = ""
    }

    function searchSupplier() {
        supplierResults = purchaseCtrl.pickSuppliers(supplierField.text.trim())
        supplierList.currentIndex = 0
    }

    function acceptSupplier() {
        if (supplierResults.length === 0) {
            if (supplierId > 0)
                invoiceField.forceActiveFocus()
            else
                searchSupplier()
            return
        }
        chooseSupplier(supplierResults[Math.max(0, supplierList.currentIndex)].id)
        invoiceField.forceActiveFocus()
    }

    // ---------- Productos ----------
    function focusProductSearch() {
        productField.forceActiveFocus()
        productField.selectAll()
    }

    function showProducts(text) {
        productQuery = text
        productResults = text === "" ? [] : purchaseCtrl.searchProducts(text, market ? destination : "")
        productList.currentIndex = Math.max(0, codeMatch(text))
    }

    function codeMatch(text) {
        for (var i = 0; i < productResults.length; ++i) {
            if (String(productResults[i].code).toLowerCase() === text.toLowerCase())
                return i
        }
        return -1
    }

    function submitProduct() {
        productDebounce.stop()
        var text = productField.text.trim()
        if (text === "")
            return
        if (productResults.length > 0 && productQuery === text) {
            addProduct(productResults[Math.max(0, productList.currentIndex)])
            return
        }
        showProducts(text)
        if (productResults.length === 0) {
            errorText = destination === "supply"
                    ? qsTr("No hay ningún insumo «%1». Créalo con «Nuevo insumo».").arg(text)
                    : qsTr("No se encontró «%1». Créalo primero en Productos.").arg(text)
            productField.selectAll()
            return
        }
        // Un lector de barras escribe todo y pulsa Enter: el codigo de barras exacto viene primero.
        if (productResults.length === 1 || codeMatch(text) >= 0)
            addProduct(productResults[productList.currentIndex])
        else if (/^\d{8,14}$/.test(text))
            addProduct(productResults[0])
        else
            productField.selectAll()   // varios: se elige con flechas; otro escaneo lo reemplaza
    }

    // Lectura con el foco en cantidad, costo, pago...: como si se escaneara en el buscador.
    function scanRead(code) {
        productDebounce.stop()
        focusProductSearch()
        productResults = []
        errorText = ""
        productField.text = code
        submitProduct()
    }

    // Aviso, sin bloquear: una cantidad grande que es tambien el codigo de un producto.
    function codeWarning(text) {
        var t = text.trim()
        if (!(Number(t.replace(",", ".")) >= 100))
            return ""
        var name = purchaseCtrl.productWithCode(t)
        return name === "" ? "" : qsTr("¿%1 unidades? También es el código de %2.").arg(t).arg(name)
    }

    function lineOf(productId) {
        for (var i = 0; i < lines.count; ++i) {
            if (lines.get(i).productId === productId)
                return i
        }
        return -1
    }

    // Lo que solo existe en la otra area: se ofrece crearlo en el destino.
    function offerTwin(p) {
        productField.text = ""
        productResults = []
        twinDialog.openFor(p.id, p.name, p.createIn)
    }

    function addProduct(p) {
        if (p.createIn !== undefined && p.createIn !== "") {
            offerTwin(p)
            return
        }
        errorText = ""
        productField.text = ""
        productResults = []
        var row = lineOf(p.id)
        if (row < 0) {
            lines.append({
                "productId": p.id, "code": String(p.code), "name": p.name, "unit": p.unit,
                "stockText": p.stockText, "currentCost": p.costText,
                "qty": "1", "cost": p.costText, "updateCost": true, "supply": p.supply === true, "area": p.area,
                "lineText": "", "lineOk": true, "warn": ""
            })
            row = lines.count - 1
            recalc()
        }
        focusLine(row)
    }

    function setDestination(value) {
        destination = value
        errorText = ""
        productResults = []
        focusProductSearch()
        if (productField.text.trim() !== "")
            showProducts(productField.text.trim())
    }

    function addNewSupply(productId) {
        var p = productCtrl.get(productId)
        if (!p.id)
            return
        var found = purchaseCtrl.searchProducts(p.code, "supply")
        for (var i = 0; i < found.length; ++i) {
            if (found[i].id === productId) {
                addProduct(found[i])
                return
            }
        }
    }

    function focusLine(row) {
        linesView.currentIndex = row
        linesView.forceLayout()
        linesView.positionViewAtIndex(row, ListView.Contain)
        if (linesView.currentItem)
            linesView.currentItem.focusQty()
    }

    function removeLine(row) {
        if (row < 0 || row >= lines.count)
            return
        lines.remove(row)
        recalc()
        focusProductSearch()
    }

    function items() {
        var out = []
        for (var i = 0; i < lines.count; ++i) {
            var l = lines.get(i)
            out.push({ "productId": l.productId, "qty": l.qty, "cost": l.cost, "updateCost": l.updateCost })
        }
        return out
    }

    function recalc() {
        var t = purchaseCtrl.lineTotals(items())
        totals = t
        if (!t.lines)
            return
        for (var i = 0; i < lines.count && i < t.lines.length; ++i) {
            lines.setProperty(i, "lineOk", t.lines[i].ok)
            lines.setProperty(i, "lineText", t.lines[i].ok ? t.lines[i].totalText : "—")
        }
    }

    function save() {
        if (supplierId <= 0) {
            errorText = qsTr("Elige el proveedor (o créalo con +).")
            supplierField.forceActiveFocus()
            return
        }
        var r = purchaseCtrl.savePurchase({
            "supplierId": supplierId,
            "invoice": invoiceField.text,
            "date": dateField.text,
            "note": noteField.text,
            "items": items(),
            "paid": payField.text,
            "method": tillRadio.checked ? "till" : transferRadio.checked ? "transfer" : "other"
        })
        if (!r.ok) {
            errorText = r.error
            return
        }
        savedInfo = r
        close()
        saved()
    }

    readonly property bool shortcutsActive: visible && !supplierDialog.visible && !confirmDiscard.visible
                                            && !supplyDialog.visible && !twinDialog.visible

    title: qsTr("Nueva compra")
    modal: true
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(1100, parent.width - 30)
    height: Math.min(720, parent.height - 20)
    closePolicy: Popup.NoAutoClose
    onOpened: supplierField.forceActiveFocus()

    Shortcut { sequence: "Ctrl+S"; enabled: dlg.shortcutsActive; onActivated: dlg.save() }
    Shortcut { sequence: "F2"; enabled: dlg.shortcutsActive; onActivated: dlg.focusProductSearch() }
    Shortcut { sequence: "Ctrl+N"; enabled: dlg.shortcutsActive; onActivated: supplierDialog.openNew() }
    Shortcut { sequence: "Ctrl+D"; enabled: dlg.shortcutsActive; onActivated: dlg.removeLine(linesView.currentIndex) }

    ListModel { id: lines }

    Timer {
        id: productDebounce
        interval: 220
        onTriggered: dlg.showProducts(productField.text.trim())
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 8
        // Esc: cierra la lista abierta o pide confirmar antes de perder lo escrito.
        Keys.onEscapePressed: {
            if (dlg.productResults.length > 0 || dlg.supplierResults.length > 0) {
                dlg.productResults = []
                dlg.supplierResults = []
            } else {
                dlg.requestClose()
            }
        }

        // ---------- Encabezado ----------
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Label { text: qsTr("Proveedor *") }
            AppTextField {
                tone: Theme.section("compras")
                id: supplierField
                scanSafe: false
                Layout.fillWidth: true
                selectByMouse: true
                placeholderText: qsTr("Escribe el nombre y pulsa Enter (↓ para ver todos)")
                onTextEdited: { dlg.supplierId = 0; dlg.supplierInfo = ({}); dlg.searchSupplier() }
                onAccepted: dlg.acceptSupplier()
                onActiveFocusChanged: if (!activeFocus) dlg.supplierResults = []
                Keys.onDownPressed: {
                    if (dlg.supplierResults.length === 0)
                        dlg.searchSupplier()
                    else
                        supplierList.incrementCurrentIndex()
                }
                Keys.onUpPressed: supplierList.decrementCurrentIndex()
                HelpTip { text: qsTr("A quién le compraste. Escribe parte del nombre, elige con ↑ ↓ y Enter.") }

                Popup {
                    y: supplierField.height + 2
                    width: supplierField.width
                    height: Math.min(supplierList.contentHeight + 2, 260)
                    padding: 1
                    visible: dlg.visible && dlg.supplierResults.length > 0
                    closePolicy: Popup.NoAutoClose
                    focus: false
                    background: Rectangle { color: Theme.surface; border.color: Theme.section("compras"); radius: Theme.radius }
                    ListView {
                        id: supplierList
                        anchors.fill: parent
                        clip: true
                        model: dlg.supplierResults
                        highlightMoveDuration: 0
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: ScrollBar { }
                        delegate: Rectangle {
                            width: supplierList.width
                            height: 36
                            color: ListView.isCurrentItem ? Theme.selected("compras") : "transparent"
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 10
                                Label { text: modelData.name; Layout.fillWidth: true; elide: Text.ElideRight }
                                Label {
                                    visible: modelData.balance !== 0
                                    text: modelData.balance > 0 ? qsTr("debemos %1").arg(modelData.balanceText) : qsTr("a favor %1").arg(modelData.balanceText)
                                    color: Theme.textMuted
                                    font.pixelSize: Theme.fontSmall
                                }
                            }
                            MouseArea {
                                anchors.fill: parent
                                onClicked: { dlg.chooseSupplier(modelData.id); invoiceField.forceActiveFocus() }
                            }
                        }
                    }
                }
            }
            AppButton {
                tone: Theme.section("compras")
                text: "+"
                implicitWidth: 36
                focusPolicy: Qt.NoFocus
                onClicked: supplierDialog.openNew()
                HelpTip { text: qsTr("Crear un proveedor nuevo (Ctrl+N).") }
            }
            Label { text: qsTr("Factura") }
            AppTextField {
                tone: Theme.section("compras")
                id: invoiceField
                Layout.preferredWidth: 150
                maximumLength: 40
                placeholderText: qsTr("Opcional")
                onAccepted: dateField.forceActiveFocus()
                HelpTip { text: qsTr("Número de la factura o vale del proveedor. Sirve para buscar la compra después.") }
            }
            Label { text: qsTr("Fecha") }
            AppTextField {
                tone: Theme.section("compras")
                id: dateField
                Layout.preferredWidth: 120
                inputMask: "99/99/9999"
                onAccepted: dlg.focusProductSearch()
                HelpTip { text: qsTr("Día de la compra (dd/mm/aaaa). Puede ser anterior a hoy, nunca futura.") }
            }
        }
        Label {
            visible: dlg.supplierId > 0 && dlg.supplierInfo.balance !== 0
            text: dlg.supplierInfo.balance > 0 ? qsTr("Ya le debemos %1").arg(dlg.supplierInfo.balanceText)
                                               : qsTr("Tenemos saldo a favor: %1").arg(dlg.supplierInfo.balanceText || "")
            color: dlg.supplierInfo.balance > 0 ? Theme.warning : Theme.success
            font.pixelSize: Theme.fontSmall
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            AppButton {
                visible: dlg.market
                implicitHeight: 44
                keepIcon: true
                iconName: "sale"
                text: qsTr("Mercado")
                tone: Theme.areaColor("market")
                kind: dlg.destination === "market" ? "primary" : "secondary"
                focusPolicy: Qt.NoFocus
                onClicked: dlg.setDestination("market")
                HelpTip { text: qsTr("El buscador muestra los productos del mercado.") }
            }
            AppButton {
                visible: dlg.market
                implicitHeight: 44
                keepIcon: true
                iconName: "kitchen"
                text: qsTr("Cafetería")
                tone: Theme.areaColor("cafe")
                kind: dlg.destination === "cafe" ? "primary" : "secondary"
                focusPolicy: Qt.NoFocus
                onClicked: dlg.setDestination("cafe")
                HelpTip { text: qsTr("El buscador muestra lo que la cafetería vende cerrado.") }
            }
            AppButton {
                visible: dlg.market
                implicitHeight: 44
                keepIcon: true
                iconName: "container"
                text: qsTr("Insumos")
                tone: Theme.section("insumos")
                kind: dlg.destination === "supply" ? "primary" : "secondary"
                focusPolicy: Qt.NoFocus
                onClicked: dlg.setDestination("supply")
                HelpTip { text: qsTr("El buscador muestra los insumos de la cocina. Van a su propia existencia.") }
            }

        AppTextField {
            tone: Theme.section("compras")
            id: productField
            scanSafe: false
            Layout.fillWidth: true
            implicitHeight: 44
            font.pixelSize: Theme.fontSize + 2
            selectByMouse: true
            placeholderText: qsTr("Escanea o escribe código o nombre del producto y pulsa Enter (F2)")
            onTextEdited: { dlg.errorText = ""; productDebounce.restart() }
            onAccepted: dlg.submitProduct()
            onActiveFocusChanged: if (!activeFocus) { productDebounce.stop(); dlg.productResults = [] }
            Keys.onDownPressed: productList.incrementCurrentIndex()
            Keys.onUpPressed: productList.decrementCurrentIndex()
            HelpTip { text: qsTr("Cada producto que agregas es una línea de la compra. Si ya está, te lleva a su línea.") }

            Popup {
                y: productField.height + 2
                width: productField.width
                height: Math.min(productList.contentHeight + 2, 300)
                padding: 1
                visible: dlg.visible && dlg.productResults.length > 0
                closePolicy: Popup.NoAutoClose
                focus: false
                background: Rectangle { color: Theme.surface; border.color: Theme.section("compras"); radius: Theme.radius }
                ListView {
                    id: productList
                    anchors.fill: parent
                    clip: true
                    model: dlg.productResults
                    highlightMoveDuration: 0
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar { }
                    delegate: Rectangle {
                        width: productList.width
                        height: 38
                        color: ListView.isCurrentItem ? Theme.selected("compras") : "transparent"
                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 12
                            Label { text: modelData.code; color: Theme.textMuted; Layout.preferredWidth: 90; elide: Text.ElideRight }
                            Label { text: modelData.name; Layout.fillWidth: true; elide: Text.ElideRight }
                            Label {
                                visible: modelData.createIn === ""
                                text: qsTr("stock %1 %2").arg(modelData.stockText).arg(modelData.unit)
                                color: Theme.textMuted
                                font.pixelSize: Theme.fontSmall
                            }
                            Label {
                                visible: modelData.createIn === ""
                                text: qsTr("costo %1").arg(modelData.costText)
                                Layout.preferredWidth: 110
                                horizontalAlignment: Text.AlignRight
                            }
                            Badge {
                                visible: modelData.createIn !== ""
                                text: qsTr("Crear en %1").arg(Theme.areaName(modelData.createIn))
                                tone: Theme.areaColor(modelData.createIn)
                            }
                        }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: dlg.addProduct(modelData)
                        }
                    }
                }
            }
        }

            AppButton {
                visible: dlg.market && dlg.destination === "supply"
                implicitHeight: 44
                tone: Theme.section("insumos")
                iconName: "add"
                keepIcon: true
                text: qsTr("Nuevo insumo")
                focusPolicy: Qt.NoFocus
                onClicked: supplyDialog.openNew()
                HelpTip { text: qsTr("Crea un insumo y lo añade a esta compra.") }
            }
        }

        // ---------- Lineas ----------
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
                    section: "compras"
                    Layout.fillWidth: true
                    height: 30
                    Row {
                        anchors.fill: parent
                        anchors.leftMargin: 10
                        anchors.rightMargin: 10
                        spacing: 8
                        Label { width: linesView.nameWidth; height: parent.height; verticalAlignment: Text.AlignVCenter; text: qsTr("Producto"); font.bold: true; color: Theme.textMuted }
                        Label { width: 100; height: parent.height; verticalAlignment: Text.AlignVCenter; text: qsTr("Cantidad"); font.bold: true; color: Theme.textMuted }
                        Label { width: 110; height: parent.height; verticalAlignment: Text.AlignVCenter; text: qsTr("Costo unitario"); font.bold: true; color: Theme.textMuted }
                        Label {
                            width: 130; height: parent.height; verticalAlignment: Text.AlignVCenter; text: qsTr("Actualizar costo"); font.bold: true; color: Theme.textMuted
                            HelpTip { text: qsTr("Marcado: este costo pasa a ser el costo del producto y se usa en la ganancia de las ventas siguientes.") }
                        }
                        Label { width: 110; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Total"); font.bold: true; color: Theme.textMuted }
                    }
                }
                ListView {
                    id: linesView
                    readonly property int nameWidth: Math.max(150, width - 20 - 100 - 110 - 130 - 110 - 36 - 40)
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    model: lines
                    cacheBuffer: 2000
                    highlightMoveDuration: 0
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar { }

                    // FocusScope: al cambiar la linea actual, la lista le da el foco a la linea entera;
                    // asi vuelve al campo donde se hizo clic en vez de quitarselo.
                    delegate: FocusScope {
                        id: lineRow
                        function focusQty() {
                            qtyInput.forceActiveFocus()
                            qtyInput.selectAll()
                        }
                        width: linesView.width
                        height: 46
                        Rectangle {
                            anchors.fill: parent
                            color: lineRow.ListView.isCurrentItem ? Theme.selected("compras") : (index % 2 ? Theme.surfaceAlt : Theme.surface)
                        }
                        Row {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 10
                            spacing: 8
                            Column {
                                width: linesView.nameWidth
                                anchors.verticalCenter: parent.verticalCenter
                                Row {
                                    width: parent.width
                                    spacing: 6
                                    Badge {
                                        id: areaBadge
                                        visible: dlg.market
                                        text: model.supply ? qsTr("Insumos") : model.area === "cafe" ? qsTr("Cafetería") : qsTr("Mercado")
                                        tone: model.supply ? Theme.section("insumos") : Theme.areaColor(model.area)
                                        implicitHeight: 18
                                    }
                                    Label {
                                        width: parent.width - (areaBadge.visible ? areaBadge.width + 6 : 0)
                                        text: model.name
                                        elide: Text.ElideRight
                                    }
                                }
                                Label {
                                    width: parent.width
                                    text: model.warn !== "" ? model.warn
                                          : qsTr("%1 · stock %2 %3 · costo actual %4").arg(model.code).arg(model.stockText).arg(model.unit).arg(model.currentCost)
                                    color: model.warn !== "" ? Theme.text : Theme.textMuted
                                    font.bold: model.warn !== ""
                                    font.pixelSize: Theme.fontSmall
                                    elide: Text.ElideRight
                                    background: Rectangle {
                                        visible: model.warn !== ""
                                        color: Theme.tint(Theme.warning, 0.4)
                                        radius: Theme.radiusSmall
                                    }
                                }
                            }
                            AppTextField {
                                tone: Theme.section("compras")
                                id: qtyInput
                                property string before: ""
                                width: 100
                                anchors.verticalCenter: parent.verticalCenter
                                selectByMouse: true
                                inputMethodHints: Qt.ImhFormattedNumbersOnly
                                color: model.lineOk ? Theme.text : Theme.danger
                                text: model.qty
                                onTextChanged: if (text !== model.qty) { lines.setProperty(index, "qty", text); lines.setProperty(index, "warn", ""); dlg.recalc() }
                                onActiveFocusChanged: {
                                    if (activeFocus) {
                                        before = text
                                        linesView.currentIndex = index
                                    } else {
                                        lines.setProperty(index, "warn", dlg.codeWarning(text))
                                    }
                                }
                                onAccepted: {
                                    // Si se escaneo otro producto estando en la cantidad, no es una cantidad.
                                    var scanned = text.trim()
                                    if (/^\d{8,14}$/.test(scanned)) {
                                        text = before
                                        productField.text = scanned
                                        dlg.submitProduct()
                                    } else {
                                        costInput.forceActiveFocus()
                                        costInput.selectAll()
                                    }
                                }
                            }
                            AppTextField {
                                tone: Theme.section("compras")
                                id: costInput
                                width: 110
                                anchors.verticalCenter: parent.verticalCenter
                                selectByMouse: true
                                inputMethodHints: Qt.ImhFormattedNumbersOnly
                                color: model.lineOk ? Theme.text : Theme.danger
                                text: model.cost
                                onTextChanged: if (text !== model.cost) { lines.setProperty(index, "cost", text); dlg.recalc() }
                                onActiveFocusChanged: if (activeFocus) linesView.currentIndex = index
                                onAccepted: dlg.focusProductSearch()
                            }
                            AppCheckBox {
                                tone: Theme.section("compras")
                                width: 130
                                anchors.verticalCenter: parent.verticalCenter
                                checked: model.updateCost
                                onToggled: lines.setProperty(index, "updateCost", checked)
                                onActiveFocusChanged: if (activeFocus) linesView.currentIndex = index
                            }
                            Label {
                                width: 110
                                height: parent.height
                                verticalAlignment: Text.AlignVCenter
                                horizontalAlignment: Text.AlignRight
                                text: model.lineText
                                font.bold: true
                                color: model.lineOk ? Theme.text : Theme.danger
                            }
                            AppButton {
                                tone: Theme.section("compras")
                                width: 36
                                anchors.verticalCenter: parent.verticalCenter
                                text: "✕"
                                focusPolicy: Qt.NoFocus
                                onClicked: dlg.removeLine(index)
                                HelpTip { text: qsTr("Quitar esta línea (Ctrl+D quita la línea elegida).") }
                            }
                        }
                    }

                    EmptyState {
                        parent: linesView
                        iconName: Theme.sectionIcon("compras")
                        anchors.centerIn: parent
                        visible: lines.count === 0
                        hint: qsTr("Sin productos. Escanea o busca el primero arriba.")
                    }
                }
            }
        }

        // ---------- Total y pago ----------
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Label { text: qsTr("Nota") }
            AppTextField {
                tone: Theme.section("compras")
                id: noteField
                Layout.fillWidth: true
                maximumLength: 200
                placeholderText: qsTr("Opcional")
            }
            Label { text: qsTr("Total:"); font.pixelSize: Theme.fontLarge; Layout.leftMargin: 16 }
            Label {
                text: (dlg.totals.totalText || "0.00") + " " + saleCtrl.baseCurrency
                font.pixelSize: 28
                font.bold: true
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Label { text: qsTr("Pago ahora") }
            AppTextField {
                tone: Theme.section("compras")
                id: payField
                Layout.preferredWidth: 130
                inputMethodHints: Qt.ImhFormattedNumbersOnly
                placeholderText: "0.00"
                color: dlg.paidCents < 0 ? Theme.danger : Theme.text
                onAccepted: dlg.save()
                HelpTip { text: qsTr("Lo que pagas en este momento. Vacío o 0: queda todo a deber.") }
            }
            AppButton {
                tone: Theme.section("compras")
                text: qsTr("Pagar todo")
                enabled: dlg.totals.total > 0
                onClicked: payField.text = dlg.totals.totalText
                Keys.onReturnPressed: clicked()
                Keys.onEnterPressed: clicked()
            }
            AppRadioButton {
                tone: Theme.section("compras")
                id: tillRadio
                text: qsTr("Efectivo de la caja")
                enabled: cashCtrl.isOpen
                HelpTip { text: qsTr("Sale de la gaveta: se registra un retiro. Necesita la caja abierta.") }
            }
            AppRadioButton { tone: Theme.section("compras"); id: transferRadio; text: qsTr("Transferencia") }
            AppRadioButton {
                tone: Theme.section("compras")
                id: otherRadio
                text: qsTr("Otro dinero")
                HelpTip { text: qsTr("Dinero que no está en la gaveta. No toca la caja.") }
            }
            Label {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignRight
                elide: Text.ElideRight
                font.bold: true
                readonly property real pending: (dlg.totals.total || 0) - Math.max(0, dlg.paidCents)
                text: dlg.paidCents < 0 ? qsTr("Pago no válido")
                      : pending < 0 ? qsTr("Pago mayor que el total")
                      : dlg.totals.total > 0 && pending === 0 ? qsTr("Pagada completa")
                      : qsTr("Queda a deber: %1").arg(fmt.money(pending))
                color: dlg.paidCents < 0 || pending < 0 ? Theme.danger : pending > 0 ? Theme.warning : Theme.success
            }
        }

        Label {
            Layout.fillWidth: true
            visible: dlg.errorText !== ""
            text: dlg.errorText
            color: Theme.danger
            wrapMode: Text.Wrap
        }

        RowLayout {
            Layout.fillWidth: true
            Label {
                Layout.fillWidth: true
                text: qsTr("Enter: cantidad → costo → buscador · F2 buscar · Ctrl+D quitar línea · Ctrl+S guardar")
                color: Theme.textMuted
                font.pixelSize: Theme.fontSmall
                elide: Text.ElideRight
            }
            AppButton { tone: Theme.section("compras"); text: qsTr("Cancelar (Esc)"); onClicked: dlg.requestClose() }
            PrimaryButton { tone: Theme.section("compras"); iconName: "save"; text: qsTr("Guardar compra (Ctrl+S)"); onClicked: dlg.save() }
        }
    }

    TwinDialog {
        id: twinDialog
        helpTopic: "compras"
        onCreated: dlg.addProduct(createdProduct)
        onClosed: dlg.focusProductSearch()
    }

    SupplyDialog {
        id: supplyDialog
        helpTopic: "compras"
        onSaved: dlg.addNewSupply(supplyDialog.savedId)
        onClosed: if (lines.count === 0) dlg.focusProductSearch()
    }

    SupplierDialog {
        id: supplierDialog
        // "closed" puede llegar antes que "saved": el foco se pone en los dos.
        onSaved: { dlg.chooseSupplier(supplierDialog.savedId); invoiceField.forceActiveFocus() }
        onClosed: {
            if (dlg.supplierId > 0)
                invoiceField.forceActiveFocus()
            else
                supplierField.forceActiveFocus()
        }
    }

    AppDialog {
        section: "compras"
        id: confirmDiscard
        title: qsTr("Descartar la compra")
        modal: true
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: 440
        onOpened: keepButton.forceActiveFocus()
        onClosed: if (dlg.visible) dlg.focusProductSearch()
        ColumnLayout {
            anchors.fill: parent
            spacing: Theme.spacing
            Label {
                Layout.preferredWidth: 400
                wrapMode: Text.Wrap
                text: qsTr("Esta compra todavía no se guardó (%1 línea(s)). ¿Descartarla?").arg(lines.count)
            }
            RowLayout {
                Layout.alignment: Qt.AlignRight
                AppButton {
                    kind: "danger"
                    tone: Theme.section("compras")
                    text: qsTr("Sí, descartar")
                    onClicked: { confirmDiscard.close(); dlg.close() }
                    Keys.onReturnPressed: clicked()
                    Keys.onEnterPressed: clicked()
                }
                PrimaryButton {
                    tone: Theme.section("compras")
                    id: keepButton
                    text: qsTr("Seguir editando (Enter)")
                    onClicked: confirmDiscard.close()
                    Keys.onReturnPressed: clicked()
                    Keys.onEnterPressed: clicked()
                }
            }
        }
    }
}
