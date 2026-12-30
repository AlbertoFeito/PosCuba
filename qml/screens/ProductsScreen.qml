import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

Item {
    id: root

    readonly property bool interactive: visible && !productDialog.visible && !confirmDialog.visible
                                       && !priceDialog.visible && !importDialog.visible
    readonly property int colCode: Theme.compact ? 66 : 120
    readonly property int colCategory: Theme.compact ? 110 : 170
    readonly property int colMoney: Theme.col(110)
    readonly property int colStock: Theme.col(120)
    readonly property int colButton: market ? (Theme.compact ? 62 : 90) : 0

    // Cada area lista lo suyo: Mercado sus cerrados; Cafeteria el menu (elaborados y cerrados).
    // Los insumos se crean y editan en la pantalla Insumos.
    readonly property bool market: app.marketEdition === true
    readonly property bool cafeArea: market && areaCtrl.area === "cafe"
    readonly property string kind: productCtrl.kindFilter
    readonly property color tone: Theme.section("productos")

    function newProduct(newKind) {
        productDialog.openNew(newKind || (cafeArea && kind !== "closed" ? "prepared" : "closed"))
    }

    function showFilter(value) {
        productCtrl.kindFilter = value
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

    // Pone o quita el boton de Venta sin abrir la ficha.
    function setButton(row, on) {
        var r = productCtrl.setInMenu(productCtrl.products.idAt(row), on)
        if (!r.ok)
            notify(r.error, true)
        return r.ok
    }

    function toggleButtonCurrent() {
        var item = list.currentItem
        if (market && item && item.isActive && setButton(list.currentIndex, !item.hasButton))
            notify(item.hasButton ? qsTr("«%1» sale como botón en Venta.").arg(item.productName)
                                  : qsTr("«%1» ya no sale como botón.").arg(item.productName), false)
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
    Shortcut { sequence: "Ctrl+P"; enabled: root.interactive; onActivated: priceDialog.openNew() }
    Shortcut { sequence: "Ctrl+I"; enabled: root.interactive; onActivated: importDialog.openNew() }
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
    Shortcut { sequence: "Ctrl+B"; enabled: root.interactive && root.market; onActivated: root.toggleButtonCurrent() }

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
            areaBound: true
            title: root.cafeArea ? qsTr("Menú") : qsTr("Productos")
            subtitle: qsTr("Catálogo, precios y costos")
            HelpButton { topic: "productos" }
            AppButton {
                tone: root.tone
                iconName: "price"
                text: qsTr("Cambiar precios…")
                focusPolicy: Qt.NoFocus
                onClicked: priceDialog.openNew()
                HelpTip { text: qsTr("Sube o baja precios en lote (todos o una categoría) con un porcentaje y redondeo. Muestra la lista antes de aplicar. Atajo: Ctrl+P.") }
            }
            AppButton {
                tone: root.tone
                iconName: "upload"
                text: qsTr("Importar / exportar…")
                focusPolicy: Qt.NoFocus
                onClicked: importDialog.openNew()
                HelpTip { text: qsTr("Carga productos desde un archivo de Excel (CSV) o guarda el catálogo completo en uno. Atajo: Ctrl+I.") }
            }
            PrimaryButton {
                visible: !root.cafeArea
                tone: root.tone
                iconName: "add"
                text: qsTr("Nuevo producto (Ctrl+N)")
                focusPolicy: Qt.NoFocus
                onClicked: root.newProduct("closed")
                HelpTip { text: qsTr("Crea un producto. El código se propone solo; nombre, código y precio de venta son obligatorios.") }
            }
        }

        // Cafeteria: que se ve y que se crea.
        RowLayout {
            visible: root.cafeArea
            Layout.fillWidth: true
            spacing: Theme.sp2
            Repeater {
                model: 3
                AppButton {
                    readonly property string value: ["", "prepared", "closed"][index]
                    tone: root.tone
                    text: [qsTr("Todo"), qsTr("Elaborados"), qsTr("Listos para vender")][index]
                    kind: root.kind === value ? "primary" : "secondary"
                    focusPolicy: Qt.NoFocus
                    onClicked: root.showFilter(value)
                }
            }
            Item { Layout.fillWidth: true }
            PrimaryButton {
                tone: root.tone
                iconName: "add"
                text: qsTr("Nuevo elaborado")
                focusPolicy: Qt.NoFocus
                onClicked: root.newProduct("prepared")
                HelpTip { text: qsTr("Algo que se prepara aquí y se vende por raciones (Ctrl+N).") }
            }
            PrimaryButton {
                tone: root.tone
                iconName: "add"
                text: qsTr("Nuevo producto")
                focusPolicy: Qt.NoFocus
                onClicked: root.newProduct("closed")
                HelpTip { text: qsTr("Algo que se compra hecho y la cafetería vende listo: refresco frío, jugo…") }
            }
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
                    } else {
                        searchField.selectAll()   // rechazado: el siguiente escaneo lo reemplaza
                    }
                }
                Keys.onEscapePressed: searchField.text = ""
                HelpTip { text: qsTr("Filtra mientras escribes. Con el lector de barras, escanea: si hay un solo resultado se abre para editar. ↓ baja a la lista, Esc borra.") }
            }

            AppComboBox {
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
                        Label { width: root.colCategory; height: parent.height; verticalAlignment: Text.AlignVCenter; text: qsTr("Categoría"); font.bold: true; color: Theme.textMuted }
                        Label { width: root.colMoney; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Costo"); font.bold: true; color: Theme.textMuted; HelpTip { text: qsTr("Precio de costo: lo que te cuesta a ti. Se usa para calcular la ganancia.") } }
                        Label { width: root.colMoney; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Precio"); font.bold: true; color: Theme.textMuted }
                        Label { width: root.colStock; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: root.cafeArea ? qsTr("Quedan") : qsTr("Stock"); font.bold: true; color: Theme.textMuted; HelpTip { text: qsTr("Existencia actual. En rojo si está en el stock mínimo o por debajo.") } }
                        Label { visible: root.market; width: root.colButton; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignHCenter; text: qsTr("Botón"); font.bold: true; color: Theme.textMuted; HelpTip { text: qsTr("Marcado: sale como botón en la pantalla de Venta mientras tenga existencias. Ctrl+B lo cambia en el producto elegido.") } }
                    }
                }

                ListView {
                    id: list
                    readonly property int nameWidth: Math.max(160, width - 24 - root.colCode - root.colCategory
                                                                  - 2 * root.colMoney - root.colStock - root.colButton)
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    model: productCtrl.products
                    highlightMoveDuration: 0
                    keyNavigationWraps: false
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar { }

                    Keys.forwardTo: [listCatcher]
                    ScanCatcher {
                        id: listCatcher
                        target: searchField
                    }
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
                        readonly property bool hasButton: model.inMenu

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
                                        visible: root.cafeArea && model.prepared && root.kind === ""
                                        text: Theme.compact ? qsTr("Elab.") : qsTr("Elaborado")
                                        tone: Theme.areaColor("cafe")
                                    }
                                }
                            }
                            Label { width: root.colCategory; height: parent.height; verticalAlignment: Text.AlignVCenter; text: model.categoryName; color: Theme.textMuted; elide: Text.ElideRight }
                            Label { width: root.colMoney; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: model.costText; color: Theme.textMuted }
                            Label { width: root.colMoney; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: model.priceText; font.bold: true }
                            Label {
                                width: root.colStock; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight
                                text: model.stockText + " " + model.unit
                                color: model.lowStock ? Theme.danger : Theme.text
                                font.bold: model.lowStock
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

                        // Encima del MouseArea: marcar no abre ni mueve nada.
                        AppCheckBox {
                            visible: root.market
                            objectName: "buttonCheck"
                            anchors.right: parent.right
                            anchors.rightMargin: 12
                            width: root.colButton
                            height: parent.height
                            leftPadding: Math.round((width - indicator.width) / 2)
                            tone: Theme.areaColor(model.area)
                            enabled: row.isActive
                            focusPolicy: Qt.NoFocus
                            checked: row.hasButton
                            onToggled: {
                                list.currentIndex = index
                                root.setButton(index, checked)
                                checked = Qt.binding(function() { return row.hasButton })
                            }
                        }
                    }

                    EmptyState {
                        parent: list
                        iconName: Theme.sectionIcon("productos")
                        anchors.centerIn: parent
                        visible: list.count === 0
                        hint: productCtrl.searchText !== "" ? qsTr("Sin resultados para «%1».").arg(productCtrl.searchText)
                                                            : qsTr("No hay productos. Crea el primero con Ctrl+N.")
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Label {
                text: qsTr("%n producto(s)", "", list.count) + "   ·   "
                      + (root.market ? qsTr("Enter/F3: editar   Ctrl+B: botón   Supr: desactivar/reactivar   Esc: volver a buscar")
                                     : qsTr("Enter/F3: editar   Supr: desactivar/reactivar   Esc: volver a buscar"))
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
