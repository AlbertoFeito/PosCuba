import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

// Compras a proveedores y cuentas por pagar.
Item {
    id: root

    property var purchaseRows: []
    property var supplierRows: []
    property var filterSuppliers: []
    property var detail: ({})
    property var entries: []
    property int selectedPurchaseId: 0
    property int selectedSupplierId: 0
    property bool syncing: false

    readonly property var purchasesSource: purchaseCtrl.purchases
    readonly property var suppliersSource: purchaseCtrl.suppliers
    readonly property bool purchasesTab: tabs.currentIndex === 0
    readonly property bool hasDetail: detail.ok === true
    readonly property var supplier: supplierList.currentIndex >= 0 && supplierList.currentIndex < supplierRows.length
                                    ? supplierRows[supplierList.currentIndex] : null
    readonly property bool interactive: visible && !purchaseDialog.visible && !supplierDialog.visible
                                        && !paymentDialog.visible && !voidDialog.visible && !removeDialog.visible

    onPurchasesSourceChanged: refreshPurchases()
    onSuppliersSourceChanged: { refreshSuppliers(); refreshFilter() }

    function notify(message, isError) {
        var w = ApplicationWindow.window
        if (w && w.showToast)
            w.showToast(message, isError)
    }

    function indexOfId(rows, id) {
        for (var i = 0; i < rows.length; ++i) {
            if (rows[i].id === id)
                return i
        }
        return -1
    }

    // ---------- Compras ----------
    function refreshPurchases() {
        var rows = purchasesSource || []
        var row = indexOfId(rows, selectedPurchaseId)
        if (row < 0 && rows.length > 0)
            row = 0
        syncing = true
        purchaseRows = rows
        purchaseList.currentIndex = row
        syncing = false
        selectedPurchaseId = row >= 0 ? rows[row].id : 0
        loadDetail()
    }

    function loadDetail() {
        detail = selectedPurchaseId > 0 ? purchaseCtrl.purchase(selectedPurchaseId) : ({})
    }

    function refreshFilter() {
        var rows = [{ "id": 0, "name": qsTr("Todos los proveedores") }].concat(purchaseCtrl.pickSuppliers(""))
        filterSuppliers = rows
        supplierFilter.currentIndex = Math.max(0, indexOfId(rows, purchaseCtrl.purchaseSupplierId))
    }

    // ---------- Proveedores ----------
    function refreshSuppliers() {
        var rows = suppliersSource || []
        var row = indexOfId(rows, selectedSupplierId)
        if (row < 0 && rows.length > 0)
            row = 0
        syncing = true
        supplierRows = rows
        supplierList.currentIndex = row
        syncing = false
        selectedSupplierId = row >= 0 ? rows[row].id : 0
        loadEntries()
    }

    function loadEntries() {
        entries = selectedSupplierId > 0 ? purchaseCtrl.supplierEntries(selectedSupplierId) : []
    }

    function selectSupplier(id) {
        selectedSupplierId = id
        refreshSuppliers()
    }

    function focusSearch() {
        var field = purchasesTab ? purchaseSearch : supplierSearch
        field.forceActiveFocus()
        field.selectAll()
    }

    function newItem() {
        if (purchasesTab)
            purchaseDialog.openNew()
        else
            supplierDialog.openNew()
    }

    function askVoid() {
        if (hasDetail && !detail.voided)
            voidDialog.open()
    }

    function payCurrent() {
        if (supplier && supplier.balance > 0)
            paymentDialog.openFor(supplier.id)
    }

    function editCurrent() {
        if (supplier)
            supplierDialog.openEdit(supplier.id)
    }

    function toggleActive() {
        if (!supplier)
            return
        var wasActive = supplier.active
        var r = purchaseCtrl.setSupplierActive(supplier.id, !wasActive)
        notify(r.ok ? (wasActive ? qsTr("Proveedor desactivado.") : qsTr("Proveedor reactivado.")) : r.error, !r.ok)
    }

    function askRemove(entry) {
        if (entry && entry.removable) {
            removeDialog.entry = entry
            removeDialog.open()
        }
    }

    onVisibleChanged: {
        if (visible) {
            purchaseCtrl.reload()
            refreshPurchases()
            refreshSuppliers()
            refreshFilter()
            focusSearch()
        }
    }

    Shortcut { sequence: "Ctrl+N"; enabled: root.interactive; onActivated: root.newItem() }
    Shortcut { sequence: "F2"; enabled: root.interactive; onActivated: root.focusSearch() }
    Shortcut { sequence: "Ctrl+Tab"; enabled: root.interactive; onActivated: tabs.currentIndex = 1 - tabs.currentIndex }
    Shortcut { sequence: "F5"; enabled: root.interactive && !root.purchasesTab; onActivated: root.payCurrent() }
    Shortcut { sequence: "F3"; enabled: root.interactive && !root.purchasesTab; onActivated: root.editCurrent() }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: Theme.spacing

        ScreenHeader {
            Layout.fillWidth: true
            section: "compras"
            areaBound: true
            title: qsTr("Compras")
            subtitle: purchaseCtrl.creditorsCount > 0
                      ? qsTr("Por pagar: %1 %2 · %3 proveedor(es)").arg(purchaseCtrl.payablesText)
                            .arg(saleCtrl.baseCurrency).arg(purchaseCtrl.creditorsCount)
                      : qsTr("No debemos nada.")
            subtitleColor: purchaseCtrl.creditorsCount > 0 ? Theme.warning : Theme.textMuted
            subtitleTip: qsTr("Suma de lo que se debe a todos los proveedores (cuentas por pagar).")
            AppTabBar {
                tone: Theme.section("compras")
                id: tabs
                Layout.preferredWidth: Theme.col(250)
                // Despues de que el StackLayout cambie de pagina: si no, el foco (y Supr) queda en la lista oculta.
                onCurrentIndexChanged: if (root.visible) Qt.callLater(root.focusSearch)
                AppTabButton { tone: Theme.section("compras"); text: qsTr("Compras"); focusPolicy: Qt.NoFocus }
                AppTabButton { tone: Theme.section("compras"); text: qsTr("Proveedores"); focusPolicy: Qt.NoFocus }
            }
            HelpButton { topic: "compras" }
            AppButton {
                tone: Theme.section("compras")
                iconName: "download"
                visible: !root.purchasesTab
                text: qsTr("Exportar por pagar")
                focusPolicy: Qt.NoFocus
                onClicked: {
                    var r = purchaseCtrl.exportPayables("es")
                    root.notify(r.ok ? qsTr("%1 proveedor(es) guardados en %2").arg(r.count).arg(r.path) : r.error, !r.ok)
                }
                HelpTip { text: qsTr("Guarda en CSV (Excel) a quién se le debe y cuánto, en Documentos\\PosCuba\\Reportes.") }
            }
            PrimaryButton {
                tone: Theme.section("compras")
                text: root.purchasesTab ? qsTr("Nueva compra (Ctrl+N)") : qsTr("Nuevo proveedor (Ctrl+N)")
                focusPolicy: Qt.NoFocus
                onClicked: root.newItem()
                HelpTip { text: root.purchasesTab ? qsTr("Registra una factura de un proveedor con varios productos.")
                                                  : qsTr("Crea un proveedor.") }
            }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: tabs.currentIndex

            // =============== Compras ===============
            RowLayout {
                spacing: 16

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredWidth: 62
                    spacing: 8

                    // Mercado: por defecto solo las compras con algo del area abierta.
                    AppCheckBox {
                        visible: app.marketEdition === true
                        tone: Theme.section("compras")
                        text: qsTr("Ver las de las dos áreas")
                        focusPolicy: Qt.NoFocus
                        checked: purchaseCtrl.showAllAreas
                        onToggled: purchaseCtrl.showAllAreas = checked
                        HelpTip { text: qsTr("Sin marcar, salen las compras que tienen algo del área abierta.") }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        AppTextField {
                            tone: Theme.section("compras")
                            id: purchaseSearch
                            Layout.fillWidth: true
                            placeholderText: qsTr("Buscar por número, proveedor o factura (F2)")
                            selectByMouse: true
                            onTextChanged: purchaseCtrl.purchaseSearch = text
                            Keys.onDownPressed: purchaseList.forceActiveFocus()
                            Keys.onEscapePressed: text = ""
                        }
                        AppComboBox {
                            tone: Theme.section("compras")
                            id: supplierFilter
                            Layout.preferredWidth: Theme.col(220)
                            model: root.filterSuppliers
                            textRole: "name"
                            onActivated: purchaseCtrl.purchaseSupplierId = root.filterSuppliers[currentIndex].id
                            HelpTip { text: qsTr("Muestra solo las compras a un proveedor.") }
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
                                section: "compras"
                                Layout.fillWidth: true
                                height: 34
                                Row {
                                    anchors.fill: parent
                                    anchors.leftMargin: 10
                                    anchors.rightMargin: 10
                                    spacing: 8
                                    Label { width: Theme.col(55); height: parent.height; verticalAlignment: Text.AlignVCenter; text: qsTr("N.º"); font.bold: true; color: Theme.textMuted }
                                    Label { width: Theme.col(95); height: parent.height; verticalAlignment: Text.AlignVCenter; text: qsTr("Fecha"); font.bold: true; color: Theme.textMuted }
                                    Label { width: purchaseList.nameWidth; height: parent.height; verticalAlignment: Text.AlignVCenter; text: qsTr("Proveedor"); font.bold: true; color: Theme.textMuted }
                                    Label { width: Theme.col(100); height: parent.height; verticalAlignment: Text.AlignVCenter; text: qsTr("Factura"); font.bold: true; color: Theme.textMuted }
                                    Label { width: Theme.col(110); height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Total"); font.bold: true; color: Theme.textMuted }
                                }
                            }
                            ListView {
                                id: purchaseList
                                readonly property int nameWidth: Math.max(Theme.compact ? 95 : 120, width - 20 - Theme.col(55) - Theme.col(95) - Theme.col(100) - Theme.col(110) - 32)
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                clip: true
                                model: root.purchaseRows
                                highlightMoveDuration: 0
                                boundsBehavior: Flickable.StopAtBounds
                                ScrollBar.vertical: ScrollBar { }
                                onCurrentIndexChanged: {
                                    if (root.syncing || currentIndex < 0 || currentIndex >= root.purchaseRows.length)
                                        return
                                    root.selectedPurchaseId = root.purchaseRows[currentIndex].id
                                    root.loadDetail()
                                }
                                Keys.onDeletePressed: root.askVoid()
                                Keys.onEscapePressed: purchaseSearch.forceActiveFocus()

                                delegate: Rectangle {
                                    width: purchaseList.width
                                    height: 38
                                    color: ListView.isCurrentItem ? Theme.selected("compras") : (index % 2 ? Theme.surfaceAlt : Theme.surface)
                                    Row {
                                        anchors.fill: parent
                                        anchors.leftMargin: 10
                                        anchors.rightMargin: 10
                                        spacing: 8
                                        opacity: modelData.voided ? 0.5 : 1.0
                                        Label { width: Theme.col(55); height: parent.height; verticalAlignment: Text.AlignVCenter; text: modelData.number }
                                        Label { width: Theme.col(95); height: parent.height; verticalAlignment: Text.AlignVCenter; text: modelData.dateText }
                                        Label {
                                            width: purchaseList.nameWidth; height: parent.height; verticalAlignment: Text.AlignVCenter; elide: Text.ElideRight
                                            text: modelData.voided ? qsTr("ANULADA · %1").arg(modelData.supplierName) : modelData.supplierName
                                        }
                                        Label { width: Theme.col(100); height: parent.height; verticalAlignment: Text.AlignVCenter; text: modelData.invoice; elide: Text.ElideRight; color: Theme.textMuted }
                                        Label {
                                            width: Theme.col(110); height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight
                                            text: modelData.totalText
                                            font.bold: true
                                            font.strikeout: modelData.voided
                                        }
                                    }
                                    MouseArea {
                                        anchors.fill: parent
                                        onClicked: { purchaseList.currentIndex = index; purchaseList.forceActiveFocus() }
                                    }
                                }

                                EmptyState {
                                    parent: purchaseList
                                    iconName: Theme.sectionIcon("compras")
                                    anchors.centerIn: parent
                                    visible: purchaseList.count === 0
                                    hint: purchaseSearch.text !== "" || supplierFilter.currentIndex > 0
                                          ? qsTr("Ninguna compra coincide.")
                                          : qsTr("Todavía no hay compras. Registra una con «Nueva compra».")
                                }
                            }
                        }
                    }
                }

                // ---------- Detalle de la compra ----------
                Rectangle {
                    Layout.fillHeight: true
                    Layout.fillWidth: true
                    Layout.preferredWidth: 38
                    color: Theme.surface
                    border.color: Theme.border
                    radius: Theme.radius
                    clip: true

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 8
                        visible: root.hasDetail

                        Label {
                            Layout.fillWidth: true
                            text: root.hasDetail ? qsTr("Compra #%1 · %2").arg(root.detail.number).arg(root.detail.supplierName) : ""
                            font.pixelSize: Theme.fontLarge
                            font.bold: true
                            elide: Text.ElideRight
                        }
                        Label {
                            Layout.fillWidth: true
                            text: !root.hasDetail ? "" : [root.detail.dateText,
                                    root.detail.invoice !== "" ? qsTr("factura %1").arg(root.detail.invoice) : "",
                                    qsTr("registrada %1 por %2").arg(root.detail.createdText).arg(root.detail.userName)]
                                    .filter(function(t) { return t !== "" }).join(" · ")
                            color: Theme.textMuted
                            wrapMode: Text.Wrap
                        }
                        Label {
                            Layout.fillWidth: true
                            visible: root.hasDetail && root.detail.note !== ""
                            text: root.hasDetail ? root.detail.note : ""
                            color: Theme.textMuted
                            elide: Text.ElideRight
                        }
                        Label {
                            Layout.fillWidth: true
                            visible: root.hasDetail && root.detail.voided
                            text: root.hasDetail ? root.detail.voidedText : ""
                            color: Theme.danger
                            font.bold: true
                            wrapMode: Text.Wrap
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            color: Theme.bg
                            border.color: Theme.border
                            radius: Theme.radius
                            clip: true
                            ListView {
                                id: itemList
                                anchors.fill: parent
                                anchors.margins: 1
                                clip: true
                                model: root.hasDetail ? root.detail.items : []
                                boundsBehavior: Flickable.StopAtBounds
                                ScrollBar.vertical: ScrollBar { }
                                delegate: Rectangle {
                                    width: itemList.width
                                    height: 46
                                    color: index % 2 ? Theme.surfaceAlt : Theme.surface
                                    ColumnLayout {
                                        anchors.fill: parent
                                        anchors.leftMargin: 10
                                        anchors.rightMargin: 10
                                        anchors.topMargin: 4
                                        anchors.bottomMargin: 4
                                        spacing: 0
                                        RowLayout {
                                            Layout.fillWidth: true
                                            Badge {
                                                visible: app.marketEdition
                                                text: modelData.area === "supply" ? qsTr("Insumos") : Theme.areaName(modelData.area)
                                                tone: modelData.area === "supply" ? Theme.section("insumos") : Theme.areaColor(modelData.area)
                                                implicitHeight: 18
                                            }
                                            Label { text: modelData.name; Layout.fillWidth: true; elide: Text.ElideRight }
                                            Label { text: modelData.totalText; font.bold: true }
                                        }
                                        Label {
                                            Layout.fillWidth: true
                                            text: qsTr("%1 %2 × %3").arg(modelData.qtyText).arg(modelData.unit).arg(modelData.costText)
                                                  + (modelData.costChanged ? qsTr("  (antes %1)").arg(modelData.previousCostText) : "")
                                            color: modelData.costChanged ? Theme.warning : Theme.textMuted
                                            font.pixelSize: Theme.fontSmall
                                            elide: Text.ElideRight
                                        }
                                    }
                                }
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            AppButton {
                                kind: "dangerOutline"
                                tone: Theme.section("compras")
                                iconName: "undo"
                                text: qsTr("Anular (Supr)")
                                enabled: root.hasDetail && !root.detail.voided
                                focusPolicy: Qt.NoFocus
                                onClicked: root.askVoid()
                                HelpTip { text: qsTr("Deshace la compra: saca la mercancía del inventario y quita la deuda.") }
                            }
                            Label {
                                Layout.fillWidth: true
                                Layout.leftMargin: 8
                                horizontalAlignment: Text.AlignRight
                                fontSizeMode: Text.HorizontalFit
                                minimumPixelSize: 13
                                text: root.hasDetail ? qsTr("Total: %1 %2").arg(root.detail.totalText).arg(saleCtrl.baseCurrency) : ""
                                font.pixelSize: Theme.fontLarge
                                font.bold: true
                            }
                        }
                    }

                    Label {
                        anchors.centerIn: parent
                        width: parent.width - 28
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.Wrap
                        visible: !root.hasDetail
                        text: qsTr("Elige una compra para ver sus productos.")
                        color: Theme.textMuted
                    }
                }
            }

            // =============== Proveedores ===============
            RowLayout {
                spacing: 16

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredWidth: 62
                    spacing: 8

                    RowLayout {
                        Layout.fillWidth: true
                        AppTextField {
                            tone: Theme.section("compras")
                            id: supplierSearch
                            Layout.fillWidth: true
                            placeholderText: qsTr("Buscar por nombre o teléfono (F2)")
                            selectByMouse: true
                            onTextChanged: purchaseCtrl.supplierSearch = text
                            Keys.onDownPressed: supplierList.forceActiveFocus()
                            Keys.onEscapePressed: text = ""
                        }
                        AppCheckBox {
                            tone: Theme.section("compras")
                            text: qsTr("Solo con deuda")
                            checked: purchaseCtrl.onlyOwed
                            focusPolicy: Qt.NoFocus
                            onToggled: purchaseCtrl.onlyOwed = checked
                            HelpTip { text: qsTr("Muestra solo los proveedores a los que se les debe.") }
                        }
                        AppCheckBox {
                            tone: Theme.section("compras")
                            text: qsTr("Inactivos")
                            checked: purchaseCtrl.includeInactive
                            focusPolicy: Qt.NoFocus
                            onToggled: purchaseCtrl.includeInactive = checked
                            HelpTip { text: qsTr("Incluye los proveedores desactivados.") }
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
                                section: "compras"
                                Layout.fillWidth: true
                                height: 34
                                Row {
                                    anchors.fill: parent
                                    anchors.leftMargin: 10
                                    anchors.rightMargin: 10
                                    Label { width: supplierList.nameWidth; height: parent.height; verticalAlignment: Text.AlignVCenter; text: qsTr("Proveedor"); font.bold: true; color: Theme.textMuted }
                                    Label { width: Theme.col(130); height: parent.height; verticalAlignment: Text.AlignVCenter; text: qsTr("Teléfono"); font.bold: true; color: Theme.textMuted }
                                    Label {
                                        width: Theme.col(120); height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight
                                        text: qsTr("Le debemos"); font.bold: true; color: Theme.textMuted
                                        HelpTip { text: qsTr("Lo que se le debe hoy. En verde si el saldo está a nuestro favor.") }
                                    }
                                }
                            }
                            ListView {
                                id: supplierList
                                readonly property int nameWidth: Math.max(Theme.compact ? 95 : 140, width - 20 - Theme.col(130) - Theme.col(120))
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                clip: true
                                model: root.supplierRows
                                highlightMoveDuration: 0
                                boundsBehavior: Flickable.StopAtBounds
                                ScrollBar.vertical: ScrollBar { }
                                onCurrentIndexChanged: {
                                    if (root.syncing || currentIndex < 0 || currentIndex >= root.supplierRows.length)
                                        return
                                    root.selectedSupplierId = root.supplierRows[currentIndex].id
                                    root.loadEntries()
                                }
                                Keys.onReturnPressed: root.editCurrent()
                                Keys.onEnterPressed: root.editCurrent()
                                Keys.onDeletePressed: root.toggleActive()
                                Keys.onEscapePressed: supplierSearch.forceActiveFocus()

                                delegate: Rectangle {
                                    width: supplierList.width
                                    height: 38
                                    color: ListView.isCurrentItem ? Theme.selected("compras") : (index % 2 ? Theme.surfaceAlt : Theme.surface)
                                    opacity: modelData.active ? 1.0 : 0.5
                                    Row {
                                        anchors.fill: parent
                                        anchors.leftMargin: 10
                                        anchors.rightMargin: 10
                                        Label { width: supplierList.nameWidth; height: parent.height; verticalAlignment: Text.AlignVCenter; text: modelData.name; elide: Text.ElideRight; font.bold: modelData.balance > 0 }
                                        Label { width: Theme.col(130); height: parent.height; verticalAlignment: Text.AlignVCenter; text: modelData.phone; elide: Text.ElideRight; color: Theme.textMuted }
                                        Label {
                                            width: Theme.col(120); height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight
                                            text: modelData.balance === 0 ? "—" : modelData.balance < 0 ? qsTr("a favor %1").arg(modelData.balanceText) : modelData.balanceText
                                            font.bold: true
                                            color: modelData.balance < 0 ? Theme.success : modelData.balance > 0 ? Theme.warning : Theme.textMuted
                                        }
                                    }
                                    MouseArea {
                                        anchors.fill: parent
                                        onClicked: { supplierList.currentIndex = index; supplierList.forceActiveFocus() }
                                        onDoubleClicked: { supplierList.currentIndex = index; root.editCurrent() }
                                    }
                                }

                                EmptyState {
                                    parent: supplierList
                                    iconName: Theme.sectionIcon("compras")
                                    anchors.centerIn: parent
                                    visible: supplierList.count === 0
                                    hint: supplierSearch.text !== "" || purchaseCtrl.onlyOwed ? qsTr("Ningún proveedor coincide.")
                                          : qsTr("Todavía no hay proveedores. Crea uno con «Nuevo proveedor» o al registrar una compra.")
                                }
                            }
                        }
                    }
                }

                // ---------- Cuenta del proveedor ----------
                Rectangle {
                    Layout.fillHeight: true
                    Layout.fillWidth: true
                    Layout.preferredWidth: 38
                    color: Theme.surface
                    border.color: Theme.border
                    radius: Theme.radius
                    clip: true

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 8
                        visible: root.supplier !== null

                        Label {
                            Layout.fillWidth: true
                            text: root.supplier ? root.supplier.name : ""
                            font.pixelSize: Theme.fontLarge
                            font.bold: true
                            elide: Text.ElideRight
                        }
                        Label {
                            Layout.fillWidth: true
                            text: root.supplier ? [root.supplier.phone, root.supplier.note].filter(function(t) { return t !== "" }).join(" · ") : ""
                            visible: text !== ""
                            color: Theme.textMuted
                            elide: Text.ElideRight
                        }
                        Label {
                            Layout.fillWidth: true
                            text: !root.supplier ? "" : root.supplier.balance > 0 ? qsTr("Le debemos %1").arg(root.supplier.balanceText)
                                  : root.supplier.balance < 0 ? qsTr("Saldo a nuestro favor %1").arg(root.supplier.balanceText)
                                  : qsTr("No le debemos nada")
                            font.pixelSize: 24
                            font.bold: true
                            color: root.supplier && root.supplier.balance > 0 ? Theme.warning : Theme.success
                            elide: Text.ElideRight
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            PrimaryButton {
                                tone: Theme.section("compras")
                                iconName: "pay"
                                text: qsTr("Pago (F5)")
                                enabled: root.supplier !== null && root.supplier.balance > 0
                                focusPolicy: Qt.NoFocus
                                onClicked: root.payCurrent()
                                HelpTip { text: qsTr("Paga parte o todo lo que se le debe.") }
                            }
                            AppButton {
                                tone: Theme.section("compras")
                                iconName: "edit"
                                text: qsTr("Editar (F3)")
                                focusPolicy: Qt.NoFocus
                                onClicked: root.editCurrent()
                            }
                            AppButton {
                                tone: Theme.section("compras")
                                kind: root.supplier && !root.supplier.active ? "secondary" : "dangerOutline"
                                text: root.supplier && !root.supplier.active ? qsTr("Reactivar") : qsTr("Desactivar")
                                focusPolicy: Qt.NoFocus
                                onClicked: root.toggleActive()
                                HelpTip { text: qsTr("Un proveedor desactivado no aparece en las compras nuevas. No se puede desactivar mientras se le deba.") }
                            }
                        }

                        Label { text: qsTr("Cuenta"); font.bold: true; Layout.topMargin: 6 }
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            color: Theme.bg
                            border.color: ledger.activeFocus ? Theme.section("compras") : Theme.border
                            radius: Theme.radius
                            clip: true
                            ListView {
                                id: ledger
                                anchors.fill: parent
                                anchors.margins: 1
                                clip: true
                                model: root.entries
                                activeFocusOnTab: true
                                highlightMoveDuration: 0
                                boundsBehavior: Flickable.StopAtBounds
                                ScrollBar.vertical: ScrollBar { }
                                Keys.onDeletePressed: root.askRemove(root.entries[currentIndex])
                                delegate: Rectangle {
                                    width: ledger.width
                                    height: 46
                                    color: ledger.activeFocus && ListView.isCurrentItem ? Theme.selected("compras")
                                           : (index % 2 ? Theme.surfaceAlt : Theme.surface)
                                    MouseArea {
                                        anchors.fill: parent
                                        onClicked: { ledger.currentIndex = index; ledger.forceActiveFocus() }
                                    }
                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.leftMargin: 10
                                        anchors.rightMargin: 10
                                        spacing: 8
                                        ColumnLayout {
                                            Layout.fillWidth: true
                                            spacing: 0
                                            RowLayout {
                                                Layout.fillWidth: true
                                                Label { text: modelData.kindText; font.bold: true; Layout.fillWidth: true; elide: Text.ElideRight }
                                                Label {
                                                    text: modelData.amountText
                                                    font.bold: true
                                                    color: modelData.kind === "charge" ? Theme.warning : Theme.success
                                                }
                                                Label { text: qsTr("saldo %1").arg(modelData.balanceText); color: Theme.textMuted; Layout.preferredWidth: 110; horizontalAlignment: Text.AlignRight }
                                            }
                                            Label {
                                                Layout.fillWidth: true
                                                text: modelData.dateText + " · " + modelData.detail
                                                color: Theme.textMuted
                                                font.pixelSize: Theme.fontSmall
                                                elide: Text.ElideRight
                                            }
                                        }
                                        AppButton {
                                            tone: Theme.section("compras")
                                            iconName: "trash"
                                            visible: modelData.removable
                                            kind: "dangerOutline"
                                            text: qsTr("Borrar")
                                            focusPolicy: Qt.NoFocus
                                            onClicked: root.askRemove(modelData)
                                            HelpTip { text: qsTr("Borra este pago (si salió de la caja, también su retiro).") }
                                        }
                                    }
                                }
                                EmptyState {
                                    parent: ledger
                                    iconName: Theme.sectionIcon("compras")
                                    anchors.centerIn: parent
                                    visible: ledger.count === 0
                                    hint: qsTr("Sin movimientos.")
                                }
                            }
                        }
                    }

                    Label {
                        anchors.centerIn: parent
                        visible: root.supplier === null
                        text: qsTr("Elige un proveedor para ver su cuenta.")
                        color: Theme.textMuted
                    }
                }
            }
        }

        Label {
            Layout.fillWidth: true
            text: root.purchasesTab
                  ? qsTr("Ctrl+N nueva compra · F2 buscar · ↑↓ elegir · Supr anular · Ctrl+Tab proveedores")
                  : qsTr("Ctrl+N nuevo · F2 buscar · ↑↓ elegir · F5 pago · Enter/F3 editar · Ctrl+Tab compras")
            color: Theme.textMuted
            font.pixelSize: Theme.fontSmall
            elide: Text.ElideRight
        }
    }

    NewPurchaseDialog {
        id: purchaseDialog
        onSaved: {
            var r = purchaseDialog.savedInfo
            // Se quitan los filtros para que la compra nueva quede a la vista y elegida.
            purchaseSearch.text = ""
            purchaseCtrl.purchaseSupplierId = 0
            supplierFilter.currentIndex = 0
            root.selectedPurchaseId = r.id
            root.refreshPurchases()
            root.notify(qsTr("Compra #%1 guardada: %2. Queda a deber %3.").arg(r.number).arg(r.totalText).arg(r.pendingText), false)
        }
        onClosed: purchaseList.forceActiveFocus()
    }

    SupplierDialog {
        id: supplierDialog
        onSaved: { root.selectSupplier(supplierDialog.savedId); root.notify(qsTr("Proveedor guardado."), false) }
        onClosed: supplierList.forceActiveFocus()
    }

    SupplierPaymentDialog {
        id: paymentDialog
        onPaid: root.notify(paymentDialog.resultText, false)
        onClosed: supplierList.forceActiveFocus()
    }

    AppDialog {
        section: "compras"
        id: voidDialog
        onAboutToShow: help.enter("compras")
        onAboutToHide: help.leave("compras")
        title: qsTr("Anular compra")
        modal: true
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: 480
        onOpened: voidNo.forceActiveFocus()
        onClosed: purchaseList.forceActiveFocus()
        ColumnLayout {
            anchors.fill: parent
            spacing: Theme.spacing
            Label {
                Layout.preferredWidth: 440
                wrapMode: Text.Wrap
                text: root.hasDetail ? qsTr("¿Anular la compra #%1 de %2 por %3?").arg(root.detail.number)
                                           .arg(root.detail.supplierName).arg(root.detail.totalText) : ""
                font.bold: true
            }
            Label {
                Layout.preferredWidth: 440
                wrapMode: Text.Wrap
                text: qsTr("La mercancía de esta compra sale del inventario y la deuda se quita. Los pagos ya hechos no se borran: quedan como saldo a favor con el proveedor.")
            }
            RowLayout {
                Layout.alignment: Qt.AlignRight
                AppButton {
                    tone: Theme.section("compras")
                    id: voidNo
                    text: qsTr("No (Esc)")
                    onClicked: voidDialog.close()
                    Keys.onReturnPressed: clicked()
                    Keys.onEnterPressed: clicked()
                }
                PrimaryButton {
                    kind: "danger"
                    tone: Theme.section("compras")
                    text: qsTr("Sí, anular")
                    function go() {
                        var id = root.selectedPurchaseId
                        voidDialog.close()
                        var r = purchaseCtrl.voidPurchase(id)
                        root.notify(r.ok ? qsTr("Compra anulada.") : r.error, !r.ok)
                    }
                    onClicked: go()
                    Keys.onReturnPressed: go()
                    Keys.onEnterPressed: go()
                }
            }
        }
    }

    AppDialog {
        section: "compras"
        id: removeDialog
        property var entry: null
        onAboutToShow: help.enter("compras")
        onAboutToHide: help.leave("compras")
        title: qsTr("Borrar pago")
        modal: true
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: 440
        onOpened: removeNo.forceActiveFocus()
        onClosed: supplierList.forceActiveFocus()
        ColumnLayout {
            anchors.fill: parent
            spacing: Theme.spacing
            Label {
                Layout.preferredWidth: 400
                wrapMode: Text.Wrap
                text: removeDialog.entry ? qsTr("¿Borrar el pago de %1 del %2? La deuda vuelve a subir.")
                                               .arg(removeDialog.entry.amountText.replace(/^[^0-9]+/, "")).arg(removeDialog.entry.dateText) : ""
            }
            RowLayout {
                Layout.alignment: Qt.AlignRight
                AppButton {
                    tone: Theme.section("compras")
                    id: removeNo
                    text: qsTr("No (Esc)")
                    onClicked: removeDialog.close()
                    Keys.onReturnPressed: clicked()
                    Keys.onEnterPressed: clicked()
                }
                PrimaryButton {
                    kind: "danger"
                    tone: Theme.section("compras")
                    text: qsTr("Sí, borrar")
                    function go() {
                        var e = removeDialog.entry
                        removeDialog.close()
                        if (!e)
                            return
                        var r = purchaseCtrl.removePayment(e.id)
                        root.notify(r.ok ? qsTr("Pago borrado.") : r.error, !r.ok)
                    }
                    onClicked: go()
                    Keys.onReturnPressed: go()
                    Keys.onEnterPressed: go()
                }
            }
        }
    }
}
