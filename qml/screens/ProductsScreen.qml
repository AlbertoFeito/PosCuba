import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

Item {
    id: root

    readonly property bool interactive: visible && !productDialog.visible && !confirmDialog.visible
                                       && !priceDialog.visible && !importDialog.visible && !supplyDialog.visible
    readonly property int colCode: Theme.compact ? 66 : 120
    readonly property int colCategory: Theme.compact ? 110 : 170
    readonly property int colMoney: Theme.col(110)
    readonly property int colStock: Theme.col(120)

    // Pestanas (solo Mercado): "closed" Mercado, "prepared" Menu, "supply" Insumos.
    readonly property bool market: app.marketEdition === true
    // En cada area: Mercado = sus cerrados; Cafeteria = lo que vende (menu y cerrados) e insumos.
    readonly property bool cafeArea: areaCtrl.area === "cafe"
    readonly property string view: !market ? "closed" : productCtrl.kindFilter !== "" ? productCtrl.kindFilter
                                                      : cafeArea ? "prepared" : "closed"
    readonly property bool supplyView: view === "supply"
    readonly property bool menuView: view === "prepared"
    readonly property int widthCategory: supplyView ? 0 : colCategory
    readonly property int widthPrice: supplyView ? 0 : colMoney
    readonly property int widthMin: supplyView ? colStock : 0

    function newProduct() {
        if (supplyView)
            supplyDialog.openNew()
        else
            productDialog.openNew(menuView ? "prepared" : "closed")
    }

    function showTab(kind) {
        productCtrl.kindFilter = kind === "supply" ? "supply" : ""
        list.currentIndex = list.count > 0 ? 0 : -1
        focusSearch()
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

    function currentId() {
        return productCtrl.products.idAt(list.currentIndex)
    }

    function editCurrent() {
        var id = currentId()
        if (id <= 0)
            return
        if (list.currentItem && list.currentItem.isSupply)
            supplyDialog.openEdit(id)
        else
            productDialog.openEdit(id)
    }

    function toggleActiveCurrent() {
        if (list.currentItem === null)
            return
        if (list.currentItem.isActive) {
            confirmDialog.productId = currentId()
            confirmDialog.productName = list.currentItem.productName
            confirmDialog.open()
        } else {
            var r = productCtrl.setActive(currentId(), true)
            notify(r.ok ? qsTr("Producto reactivado.") : r.error, !r.ok)
        }
    }

    function selectId(id) {
        var row = productCtrl.products.rowOfId(id)
        if (row >= 0) {
            list.currentIndex = row
            list.positionViewAtIndex(row, ListView.Contain)
        }
        list.forceActiveFocus()
    }

    onVisibleChanged: {
        if (visible)
            focusSearch()
    }

    Shortcut {
        sequence: "Ctrl+N"
        enabled: root.interactive
        onActivated: root.newProduct()
    }
    Shortcut { sequence: "Ctrl+P"; enabled: root.interactive && !root.supplyView; onActivated: priceDialog.openNew() }
    Shortcut { sequence: "Ctrl+I"; enabled: root.interactive && !root.supplyView; onActivated: importDialog.openNew() }
    Shortcut {
        sequence: "F2"
        enabled: root.interactive
        onActivated: root.focusSearch()
    }
    Shortcut {
        sequence: "F3"
        enabled: root.interactive
        onActivated: root.editCurrent()
    }

    Timer {
        id: searchDebounce
        interval: 200
        onTriggered: productCtrl.searchText = searchField.text
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: Theme.spacing

        ScreenHeader {
            Layout.fillWidth: true
            section: "productos"
            title: qsTr("Productos")
            subtitle: qsTr("Catálogo, precios y costos")
            HelpButton { topic: "productos" }
            AppButton {
                visible: !root.supplyView
                tone: Theme.section("productos")
                iconName: "price"
                text: qsTr("Cambiar precios…")
                focusPolicy: Qt.NoFocus
                onClicked: priceDialog.openNew()
                HelpTip { text: qsTr("Sube o baja precios en lote (todos o una categoría) con un porcentaje y redondeo. Muestra la lista antes de aplicar. Atajo: Ctrl+P.") }
            }
            AppButton {
                visible: !root.supplyView
                tone: Theme.section("productos")
                iconName: "upload"
                text: qsTr("Importar / exportar…")
                focusPolicy: Qt.NoFocus
                onClicked: importDialog.openNew()
                HelpTip { text: qsTr("Carga productos desde un archivo de Excel (CSV) o guarda el catálogo completo en uno. Atajo: Ctrl+I.") }
            }
            PrimaryButton {
                tone: Theme.section(root.supplyView ? "insumos" : root.menuView ? "elaboracion" : "productos")
                iconName: "add"
                text: root.supplyView ? qsTr("Nuevo insumo (Ctrl+N)")
                      : root.menuView ? qsTr("Nuevo del menú (Ctrl+N)") : qsTr("Nuevo producto (Ctrl+N)")
                focusPolicy: Qt.NoFocus
                onClicked: root.newProduct()
                HelpTip { text: root.supplyView ? qsTr("Crea un insumo: no lleva precio de venta porque no se vende.")
                                : qsTr("Crea un producto. El código se propone solo; nombre, código y precio de venta son obligatorios.") }
            }
        }

        RowLayout {
            visible: root.market
            Layout.fillWidth: true
            spacing: Theme.sp2
            AppButton {
                Layout.preferredWidth: 150
                keepIcon: true
                iconName: "sale"
                visible: !root.cafeArea
                text: qsTr("Mercado")
                tone: Theme.section("venta")
                kind: root.view === "closed" ? "primary" : "secondary"
                focusPolicy: Qt.NoFocus
                onClicked: root.showTab("closed")
                HelpTip { text: qsTr("Productos cerrados que se venden tal como llegan.") }
            }
            AppButton {
                Layout.preferredWidth: 150
                keepIcon: true
                iconName: "kitchen"
                visible: root.cafeArea
                text: qsTr("Menú")
                tone: Theme.section("elaboracion")
                kind: root.menuView ? "primary" : "secondary"
                focusPolicy: Qt.NoFocus
                onClicked: root.showTab("prepared")
                HelpTip { text: qsTr("Lo que se elabora aquí y se vende por raciones.") }
            }
            AppButton {
                Layout.preferredWidth: 150
                keepIcon: true
                iconName: "container"
                visible: root.cafeArea
                text: qsTr("Insumos")
                tone: Theme.section("insumos")
                kind: root.supplyView ? "primary" : "secondary"
                focusPolicy: Qt.NoFocus
                onClicked: root.showTab("supply")
                HelpTip { text: qsTr("Lo que se usa para elaborar: tiene existencia y costo, no se vende.") }
            }
            Item { Layout.fillWidth: true }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacing

            AppTextField {
                tone: Theme.section("productos")
                id: searchField
                Layout.fillWidth: true
                placeholderText: qsTr("Buscar por nombre, código o código de barras (F2)")
                selectByMouse: true
                onTextChanged: searchDebounce.restart()
                Keys.onDownPressed: {
                    if (list.count > 0) {
                        list.currentIndex = 0
                        list.forceActiveFocus()
                    }
                }
                // Enter (o el lector de barras): aplica la búsqueda ya; si hay un solo resultado, lo abre.
                onAccepted: {
                    searchDebounce.stop()
                    productCtrl.searchText = searchField.text
                    if (list.count === 1) {
                        list.currentIndex = 0
                        root.editCurrent()
                    } else if (list.count > 1) {
                        list.currentIndex = 0
                        list.forceActiveFocus()
                    }
                }
                Keys.onEscapePressed: searchField.text = ""
                HelpTip { text: qsTr("Filtra mientras escribes. Con el lector de barras, escanea: si hay un solo resultado se abre para editar. ↓ baja a la lista, Esc borra.") }
            }

            AppComboBox {
                visible: !root.supplyView
                tone: Theme.section("productos")
                id: categoryFilter
                Layout.preferredWidth: 230
                model: productCtrl.categoryFilterModel
                textRole: "name"
                focusPolicy: Qt.NoFocus
                onActivated: productCtrl.categoryFilter = productCtrl.categoryFilterModel.idAt(currentIndex)
                HelpTip { text: qsTr("Muestra solo los productos de una categoría.") }
            }

            AppCheckBox {
                tone: Theme.section("productos")
                text: qsTr("Mostrar inactivos")
                focusPolicy: Qt.NoFocus
                checked: productCtrl.showInactive
                onToggled: productCtrl.showInactive = checked
                HelpTip { text: qsTr("Incluye los productos desactivados (atenuados) para poder reactivarlos.") }
            }
        }

        // Tabla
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
                    section: "productos"
                    Layout.fillWidth: true
                    height: 36

                    Row {
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 12
                        Label { width: root.colCode; height: parent.height; verticalAlignment: Text.AlignVCenter; text: qsTr("Código"); font.bold: true; color: Theme.textMuted }
                        Label { width: list.nameWidth; height: parent.height; verticalAlignment: Text.AlignVCenter; text: qsTr("Nombre"); font.bold: true; color: Theme.textMuted }
                        Label { visible: !root.supplyView; width: root.widthCategory; height: parent.height; verticalAlignment: Text.AlignVCenter; text: qsTr("Categoría"); font.bold: true; color: Theme.textMuted }
                        Label { width: root.colMoney; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: root.menuView ? qsTr("Costo/ración") : qsTr("Costo"); font.bold: true; color: Theme.textMuted; HelpTip { text: qsTr("Precio de costo: lo que te cuesta a ti. Se usa para calcular la ganancia.") } }
                        Label { visible: !root.supplyView; width: root.widthPrice; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Precio"); font.bold: true; color: Theme.textMuted }
                        Label { width: root.colStock; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: root.menuView ? qsTr("Raciones") : root.supplyView ? qsTr("Queda") : qsTr("Stock"); font.bold: true; color: Theme.textMuted; HelpTip { text: qsTr("Existencia actual. En rojo si está en el stock mínimo o por debajo.") } }
                        Label { visible: root.supplyView; width: root.widthMin; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Avisar en"); font.bold: true; color: Theme.textMuted }
                    }
                }

                ListView {
                    id: list
                    readonly property int nameWidth: Math.max(160, width - 24 - root.colCode - root.widthCategory
                                                                  - root.colMoney - root.widthPrice - root.colStock - root.widthMin)
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    model: productCtrl.products
                    highlightMoveDuration: 0
                    keyNavigationWraps: false
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar { }

                    Keys.onReturnPressed: root.editCurrent()
                    Keys.onEnterPressed: root.editCurrent()
                    Keys.onDeletePressed: root.toggleActiveCurrent()
                    Keys.onEscapePressed: root.focusSearch()
                    Keys.onUpPressed: {
                        if (currentIndex <= 0)
                            root.focusSearch()
                        else
                            decrementCurrentIndex()
                    }

                    delegate: Rectangle {
                        id: row
                        readonly property bool isActive: model.active
                        readonly property string productName: model.name
                        readonly property bool isSupply: model.supply

                        width: list.width
                        height: Theme.rowHeight
                        color: ListView.isCurrentItem && list.activeFocus ? Theme.selected("productos")
                               : ListView.isCurrentItem ? Qt.darker(Theme.surfaceAlt, Theme.dark ? 0.8 : 1.04)
                               : (index % 2 ? Theme.surfaceAlt : Theme.surface)

                        Row {
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 12
                            opacity: row.isActive ? 1.0 : 0.5

                            Label { width: root.colCode; height: parent.height; verticalAlignment: Text.AlignVCenter; text: model.code; elide: Text.ElideRight }
                            Item {
                                width: list.nameWidth
                                height: parent.height
                                Label {
                                    id: nameLabel
                                    height: parent.height
                                    verticalAlignment: Text.AlignVCenter
                                    width: Math.min(implicitWidth, parent.width - (badges.width > 0 ? badges.width + Theme.sp2 : 0))
                                    text: model.name + (row.isActive ? "" : "  " + qsTr("(inactivo)"))
                                    elide: Text.ElideRight
                                }
                                Row {
                                    id: badges
                                    x: nameLabel.width + Theme.sp2
                                    anchors.verticalCenter: parent.verticalCenter
                                    spacing: Theme.sp1
                                    Badge {
                                        visible: app.marketEdition && model.prepared && !root.menuView
                                        text: Theme.compact ? qsTr("Elab.") : qsTr("Elaboración")
                                        tone: Theme.section("elaboracion")
                                    }
                                    // En Mercado se marca lo que tiene boton; en Menu, solo la excepcion.
                                    Badge {
                                        visible: app.marketEdition && (root.menuView ? !model.inMenu : model.inMenu)
                                        text: root.menuView ? qsTr("Sin botón") : qsTr("Con botón")
                                        tone: root.menuView ? Theme.warning : Theme.section("venta")
                                    }
                                }
                            }
                            Label { visible: !root.supplyView; width: root.widthCategory; height: parent.height; verticalAlignment: Text.AlignVCenter; text: model.categoryName; color: Theme.textMuted; elide: Text.ElideRight }
                            Label { width: root.colMoney; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: model.costText; color: Theme.textMuted }
                            Label { visible: !root.supplyView; width: root.widthPrice; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: model.priceText; font.bold: true }
                            Label {
                                width: root.colStock; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight
                                text: model.stockText + " " + model.unit
                                color: model.lowStock ? Theme.danger : Theme.text
                                font.bold: model.lowStock
                            }
                            Label {
                                visible: root.supplyView
                                width: root.widthMin; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight
                                text: model.minStockText === "0" ? "—" : model.minStockText + " " + model.unit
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
                                root.editCurrent()
                            }
                        }
                    }

                    EmptyState {
                        parent: list
                        iconName: Theme.sectionIcon("productos")
                        anchors.centerIn: parent
                        visible: list.count === 0
                        hint: productCtrl.searchText !== "" ? qsTr("Sin resultados para «%1».").arg(productCtrl.searchText)
                                                            : root.supplyView ? qsTr("No hay insumos. Crea el primero con Ctrl+N.")
                                                                              : qsTr("No hay productos. Crea el primero con Ctrl+N.")
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Label {
                text: qsTr("%n producto(s)", "", list.count) + "   ·   "
                      + qsTr("Enter/F3: editar   Supr: desactivar/reactivar   Esc: volver a buscar")
                color: Theme.textMuted
                font.pixelSize: Theme.fontSmall
                Layout.fillWidth: true
                elide: Text.ElideRight
            }
            AppButton {
                tone: Theme.section("productos")
                iconName: "edit"
                text: qsTr("Editar")
                enabled: list.currentIndex >= 0 && list.count > 0
                focusPolicy: Qt.NoFocus
                onClicked: root.editCurrent()
                HelpTip { text: qsTr("Edita el producto elegido (también Enter, F3 o doble clic).") }
            }
            AppButton {
                tone: Theme.section("productos")
                kind: list.currentItem && !list.currentItem.isActive ? "secondary" : "dangerOutline"
                text: list.currentItem && !list.currentItem.isActive ? qsTr("Reactivar") : qsTr("Desactivar")
                enabled: list.currentIndex >= 0 && list.count > 0
                focusPolicy: Qt.NoFocus
                onClicked: root.toggleActiveCurrent()
                HelpTip { text: qsTr("Desactivar lo quita de la venta y de las búsquedas sin borrar su historial. Reactivar lo devuelve.") }
            }
        }
    }

    PriceDialog {
        id: priceDialog
        onPricesApplied: root.notify(qsTr("Precios cambiados: %n producto(s).", "", priceDialog.appliedCount), false)
        onClosed: list.forceActiveFocus()
    }

    ImportDialog {
        id: importDialog
        onImported: root.notify(importDialog.resultText, false)
        onClosed: list.forceActiveFocus()
    }

    SupplyDialog {
        id: supplyDialog
        helpTopic: "productos"
        onSaved: {
            root.notify(qsTr("Insumo guardado."), false)
            root.selectId(supplyDialog.savedId)
        }
        onClosed: list.forceActiveFocus()
    }

    ProductDialog {
        id: productDialog
        onSaved: {
            root.notify(qsTr("Producto guardado."), false)
            root.selectId(productDialog.savedId)
        }
        onClosed: if (root.visible && !list.activeFocus) list.forceActiveFocus()
    }

    AppDialog {
        section: "productos"
        id: confirmDialog
        onAboutToShow: help.enter("productos")
        onAboutToHide: help.leave("productos")
        property int productId: 0
        property string productName: ""

        title: qsTr("Desactivar producto")
        modal: true
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: 460
        onOpened: confirmButton.forceActiveFocus()

        ColumnLayout {
            anchors.fill: parent
            spacing: Theme.spacing
            Label {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("¿Desactivar «%1»?\nNo se borra: deja de aparecer en búsquedas y ventas, y se puede reactivar.")
                      .arg(confirmDialog.productName)
            }
            RowLayout {
                Layout.alignment: Qt.AlignRight
                AppButton { tone: Theme.section("productos"); text: qsTr("Cancelar (Esc)"); onClicked: confirmDialog.reject() }
                PrimaryButton {
                    kind: "danger"
                    tone: Theme.section("productos")
                    id: confirmButton
                    text: qsTr("Desactivar (Enter)")
                    onClicked: confirmDialog.accept()
                    Keys.onReturnPressed: confirmDialog.accept()
                    Keys.onEnterPressed: confirmDialog.accept()
                }
            }
        }

        onAccepted: {
            var r = productCtrl.setActive(productId, false)
            root.notify(r.ok ? qsTr("Producto desactivado.") : r.error, !r.ok)
        }
        onClosed: list.forceActiveFocus()
    }
}
