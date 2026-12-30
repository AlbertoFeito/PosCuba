import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

AppDialog {
    section: "productos"
    id: dlg
    scanSafe: true

    onAboutToShow: help.enter("productos")
    onAboutToHide: help.leave("productos")
    property int editingId: 0
    property string currentStock: ""
    property string errorText: ""
    property int savedId: 0
    signal saved()

    // Elaboracion (solo Mercado). La Tienda no muestra estos campos pero guarda lo que habia.
    readonly property bool market: app.marketEdition === true
    property string kind: "closed"
    property bool inMenu: false
    readonly property bool prepared: kind === "prepared"
    // Area del producto (la abierta al crear) y el mismo producto en la otra.
    property string area: "market"
    property var twin: ({})
    readonly property string otherArea: area === "cafe" ? "market" : "cafe"
    readonly property bool hasTwin: twin.id !== undefined

    function goTwin() {
        var id = twin.id
        close()
        areaCtrl.area = otherArea
        openEdit(id)
    }

    function setKind(k) {
        if (kind === k)
            return
        kind = k
        if (editingId === 0)
            inMenu = k === "prepared"
    }

    // Valores numericos para el calculo de ganancia (-1 = invalido)
    readonly property real costValue: costField.text.trim() === "" ? 0 : fmt.parseMoney(costField.text)
    readonly property real priceValue: fmt.parseMoney(priceField.text)

    function openNew(newKind) {
        kind = newKind === "prepared" ? "prepared" : "closed"
        inMenu = kind === "prepared"
        editingId = 0
        area = market ? areaCtrl.area : "market"
        twin = ({})
        currentStock = ""
        codeField.text = productCtrl.nextCode()
        barcodeField.text = ""
        nameField.text = ""
        categoryCombo.currentIndex = 0
        unitCombo.currentIndex = 0
        costField.text = ""
        priceField.text = ""
        minStockField.text = ""
        errorText = ""
        open()
    }

    function openEdit(productId) {
        var p = productCtrl.get(productId)
        if (!p.id)
            return
        editingId = p.id
        area = p.area
        twin = p.twin
        kind = p.kind
        inMenu = p.inMenu
        currentStock = p.stock + " " + p.unit
        codeField.text = p.code
        barcodeField.text = p.barcode
        nameField.text = p.name
        categoryCombo.currentIndex = productCtrl.categoryModel.rowOfId(p.categoryId)
        unitCombo.currentIndex = Math.max(0, productCtrl.units.indexOf(p.unit))
        costField.text = p.cost
        priceField.text = p.price
        minStockField.text = p.minStock === "0" ? "" : p.minStock
        errorText = ""
        open()
    }

    function trySave() {
        var r = productCtrl.save({
            "id": editingId,
            "code": codeField.text,
            "barcode": barcodeField.text,
            "name": nameField.text,
            "categoryId": productCtrl.categoryModel.idAt(categoryCombo.currentIndex),
            "cost": costField.text,
            "price": priceField.text,
            "unit": prepared ? "u" : unitCombo.currentText,
            "kind": kind,
            "inMenu": inMenu,
            "minStock": minStockField.text
        })
        if (r.ok) {
            savedId = r.id
            saved()
            close()
        } else {
            errorText = r.error
        }
    }

    title: {
        var t = editingId ? qsTr("Editar producto")
                          : prepared ? qsTr("Nuevo producto de elaboración") : qsTr("Nuevo producto")
        return market ? qsTr("%1 · %2").arg(t).arg(Theme.areaName(area)) : t
    }
    modal: true
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(640, parent.width - 40)
    closePolicy: Popup.CloseOnEscape
    onOpened: nameField.forceActiveFocus()

    Shortcut {
        sequence: "Ctrl+S"
        enabled: dlg.visible && !categoryDialog.visible && !twinDialog.visible
        onActivated: dlg.trySave()
    }

    TwinDialog {
        id: twinDialog
        onCreated: dlg.twin = productCtrl.get(dlg.editingId).twin
    }

    CategoryDialog {
        id: categoryDialog
        onCreated: categoryCombo.currentIndex = productCtrl.categoryModel.rowOfId(categoryDialog.createdId)
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: Theme.spacing

        GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: Theme.spacing
            rowSpacing: Theme.compact ? 6 : 10

            // En el Mercado todo es cerrado: el tipo solo se elige en la Cafeteria.
            Label { text: qsTr("Tipo"); visible: dlg.market && dlg.area === "cafe" }
            RowLayout {
                visible: dlg.market && dlg.area === "cafe"
                Layout.fillWidth: true
                spacing: Theme.sp2
                AppButton {
                    tone: Theme.section("productos")
                    text: qsTr("Producto cerrado")
                    highlighted: !dlg.prepared
                    focusPolicy: Qt.NoFocus
                    onClicked: dlg.setKind("closed")
                    HelpTip { text: qsTr("Se compra hecho y se vende igual: refrescos, cigarros, confituras.") }
                }
                AppButton {
                    tone: Theme.section("elaboracion")
                    text: qsTr("De elaboración")
                    highlighted: dlg.prepared
                    focusPolicy: Qt.NoFocus
                    onClicked: dlg.setKind("prepared")
                    HelpTip { text: qsTr("Se prepara aquí: pizza, pan con…, batidos. Su existencia son las raciones listas para vender.") }
                }
                Item { Layout.fillWidth: true }
            }

            Label { text: qsTr("Nombre *") }
            AppTextField {
                tone: Theme.section("productos")
                id: nameField
                Layout.fillWidth: true
                maximumLength: 120
                onAccepted: dlg.trySave()
                HelpTip { text: qsTr("Nombre del producto tal como saldrá en el ticket. Obligatorio, hasta 120 caracteres.") }
            }

            Label { text: qsTr("Código *") }
            RowLayout {
                Layout.fillWidth: true
                AppTextField {
                    tone: Theme.section("productos")
                    id: codeField
                    Layout.fillWidth: true
                    maximumLength: 32
                    onAccepted: dlg.trySave()
                    HelpTip { text: qsTr("Código interno, el que se escribe al vender (por ejemplo 3*16). Sin espacios y único.") }
                }
                AppButton {
                    tone: Theme.section("productos")
                    text: qsTr("Generar")
                    focusPolicy: Qt.NoFocus
                    onClicked: codeField.text = productCtrl.nextCode()
                    HelpTip { text: qsTr("Pone el siguiente número libre: el mayor código numérico existente más 1. Los códigos con letras no cuentan.") }
                }
            }

            Label { text: qsTr("Código de barras") }
            AppTextField {
                tone: Theme.section("productos")
                id: barcodeField
                scanSafe: false    // aqui si se escanea
                Layout.fillWidth: true
                maximumLength: 64
                placeholderText: qsTr("Escanear o escribir (opcional)")
                // El lector envía Enter al final: pasar al siguiente campo, no guardar.
                onAccepted: categoryCombo.forceActiveFocus()
                HelpTip { text: qsTr("Opcional. Escanéalo con el lector. Al vender sirve igual que el código. Debe ser único.") }
            }

            Label { text: qsTr("Categoría") }
            RowLayout {
                Layout.fillWidth: true
                AppComboBox {
                    tone: Theme.section("productos")
                    id: categoryCombo
                    Layout.fillWidth: true
                    model: productCtrl.categoryModel
                    textRole: "name"
                    HelpTip { text: qsTr("Agrupa los productos para filtrarlos. Opcional.") }
                }
                AppButton {
                    tone: Theme.section("productos")
                    text: "+"
                    focusPolicy: Qt.NoFocus
                    HelpTip { text: qsTr("Crea una categoría nueva y la elige para este producto.") }
                    onClicked: categoryDialog.openNew()
                }
            }

            // Con elaboracion la unidad es fija (raciones) y no se muestra.
            Label { text: dlg.prepared ? qsTr("Menú") : qsTr("Unidad"); visible: !dlg.prepared || dlg.market }
            RowLayout {
                visible: !dlg.prepared || dlg.market
                Layout.fillWidth: true
                spacing: Theme.sp4
                AppComboBox {
                    visible: !dlg.prepared
                    tone: Theme.section("productos")
                    id: unitCombo
                    Layout.preferredWidth: 140
                    model: productCtrl.units
                    HelpTip { text: qsTr("u = unidad, kg, lb, l = litro, m = metro. Con kg, lb, l y m se venden cantidades con decimales.") }
                }
                AppCheckBox {
                    visible: dlg.market
                    tone: Theme.section("productos")
                    text: qsTr("Mostrar como botón en Venta")
                    checked: dlg.inMenu
                    onToggled: dlg.inMenu = checked
                    HelpTip { text: qsTr("Sale como botón en la pantalla de Venta. Útil para lo que más se vende.") }
                }
                Item { Layout.fillWidth: true }
            }

            Label { text: dlg.prepared ? qsTr("Costo aproximado por ración") : qsTr("Precio de costo") }
            AppTextField {
                tone: Theme.section("productos")
                id: costField
                Layout.preferredWidth: 200
                placeholderText: "0.00"
                inputMethodHints: Qt.ImhFormattedNumbersOnly
                color: dlg.costValue < 0 ? Theme.danger : Theme.text
                onAccepted: dlg.trySave()
                HelpTip { text: qsTr("Lo que te cuesta cada unidad. Opcional, pero sin él la ganancia de los reportes no es real. También se actualiza al registrar entradas.") }
            }

            Label { text: qsTr("Precio de venta *") }
            AppTextField {
                tone: Theme.section("productos")
                id: priceField
                Layout.preferredWidth: 200
                placeholderText: "0.00"
                inputMethodHints: Qt.ImhFormattedNumbersOnly
                color: priceField.text !== "" && dlg.priceValue < 0 ? Theme.danger : Theme.text
                onAccepted: dlg.trySave()
                HelpTip { text: qsTr("Precio al cliente en la moneda base. Obligatorio. Cambiarlo no afecta las ventas ya hechas.") }
            }

            Label { text: dlg.prepared ? qsTr("Avisar cuando queden") : qsTr("Stock mínimo") }
            RowLayout {
                AppTextField {
                    tone: Theme.section("productos")
                    id: minStockField
                    Layout.preferredWidth: 200
                    placeholderText: qsTr("Sin alerta")
                    inputMethodHints: Qt.ImhFormattedNumbersOnly
                    onAccepted: dlg.trySave()
                    HelpTip { text: qsTr("Cuando el stock llega a este número o baja de él, el producto se marca en rojo como stock bajo. Vacío = sin alerta.") }
                }
                Label {
                    text: dlg.currentStock === "" ? ""
                          : dlg.prepared ? qsTr("Raciones listas: %1").arg(dlg.currentStock) : qsTr("Stock actual: %1").arg(dlg.currentStock)
                    color: Theme.textMuted
                }
            }
        }

        // El mismo producto en la otra area: precio y existencia propios.
        RowLayout {
            visible: dlg.market && dlg.editingId > 0 && !dlg.prepared
            Layout.fillWidth: true
            spacing: Theme.sp2
            Rectangle {
                width: 6
                Layout.preferredHeight: 34
                color: Theme.areaColor(dlg.otherArea)
            }
            Label {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: dlg.hasTwin ? qsTr("También en %1: %2 %3, %4").arg(Theme.areaName(dlg.otherArea))
                                    .arg(dlg.twin.stockText).arg(dlg.twin.unit).arg(dlg.twin.priceText)
                                  : qsTr("No está en %1.").arg(Theme.areaName(dlg.otherArea))
            }
            AppButton {
                tone: Theme.areaColor(dlg.otherArea)
                text: dlg.hasTwin ? qsTr("Ir a %1").arg(Theme.areaName(dlg.otherArea))
                                  : qsTr("Crear en %1").arg(Theme.areaName(dlg.otherArea))
                onClicked: dlg.hasTwin ? dlg.goTwin()
                                       : twinDialog.openFor(dlg.editingId, nameField.text, dlg.otherArea)
                HelpTip {
                    text: dlg.hasTwin ? qsTr("Abre su ficha en la otra área. Guarda antes lo que hayas cambiado aquí.")
                                      : qsTr("Crea el mismo producto en la otra área, con su precio, sin existencia y con el mismo código de barras.")
                }
            }
        }

        Label {
            id: marginLabel
            Layout.fillWidth: true
            visible: dlg.priceValue >= 0 && dlg.costValue >= 0 && priceField.text !== ""
            text: {
                var gain = dlg.priceValue - dlg.costValue
                if (gain < 0)
                    return qsTr("El precio de venta es menor que el costo (pérdida de %1 por unidad).")
                           .arg(fmt.money(-gain))
                var pct = dlg.costValue > 0 ? " (" + Math.round(gain * 100 / dlg.costValue) + " %)" : ""
                return qsTr("Ganancia por unidad: %1%2").arg(fmt.money(gain)).arg(pct)
            }
            color: dlg.priceValue < dlg.costValue ? Theme.warning : Theme.success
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
                text: dlg.prepared ? qsTr("Las raciones se suman en Raciones.") : qsTr("El stock se modifica en Inventario.")
                color: Theme.textMuted
                font.pixelSize: Theme.fontSmall
                Layout.fillWidth: true
            }
            AppButton {
                tone: Theme.section("productos")
                text: qsTr("Cancelar (Esc)")
                onClicked: dlg.close()
            }
            PrimaryButton {
                tone: Theme.section("productos")
                iconName: "save"
                text: qsTr("Guardar (Ctrl+S)")
                onClicked: dlg.trySave()
            }
        }
    }
}
