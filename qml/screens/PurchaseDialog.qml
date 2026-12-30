import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

// Entrada de mercancia (compra) para el producto seleccionado.
AppDialog {
    section: "inventario"
    id: dlg
    scanSafe: true

    onAboutToShow: help.enter("inventario")
    onAboutToHide: help.leave("inventario")
    property var product: ({})
    property string errorText: ""
    property string doubtText: ""   // cantidad poco creible: hay que confirmarla
    signal done()

    readonly property real qtyValue: fmt.parseQty(qtyField.text)

    function openFor(p) {
        product = p
        qtyField.text = ""
        costField.text = p.costText
        updateCost.checked = true
        noteField.text = ""
        errorText = ""
        doubtText = ""
        open()
    }

    function trySave(confirmed) {
        var r = inventoryCtrl.registerPurchase({
            "productId": product.id,
            "qty": qtyField.text,
            "cost": costField.text,
            "updateCost": updateCost.checked,
            "note": noteField.text,
            "confirmed": confirmed === true
        })
        if (r.ok) {
            done()
            close()
        } else {
            errorText = r.error
            doubtText = r.doubt || ""
            if (doubtText !== "") {
                qtyField.forceActiveFocus()
                qtyField.selectAll()
            }
        }
    }

    title: qsTr("Entrada de mercancía")
    modal: true
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(560, parent.width - 40)
    closePolicy: Popup.CloseOnEscape
    onOpened: qtyField.forceActiveFocus()

    Shortcut {
        sequence: "Ctrl+S"
        enabled: dlg.visible
        onActivated: dlg.trySave()
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: Theme.spacing

        Label {
            Layout.fillWidth: true
            text: dlg.product.name || ""
            font.bold: true
            font.pixelSize: Theme.fontSize + 2
            elide: Text.ElideRight
        }
        Label {
            text: qsTr("Stock actual: %1 %2").arg(dlg.product.stockNegative ? "-" + dlg.product.stockText : dlg.product.stockText)
                                             .arg(dlg.product.unit || "")
            color: Theme.textMuted
        }

        GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: Theme.spacing
            rowSpacing: 10

            Label { text: qsTr("Cantidad *") }
            RowLayout {
                AppTextField {
                    tone: Theme.section("inventario")
                    id: qtyField
                    Layout.preferredWidth: 160
                    inputMethodHints: Qt.ImhFormattedNumbersOnly
                    color: text !== "" && dlg.qtyValue < 0 ? Theme.danger : Theme.text
                    onTextChanged: dlg.doubtText = ""
                    onAccepted: dlg.trySave()
                    HelpTip { text: qsTr("Cantidad que entra, en la unidad del producto. Debe ser mayor que cero.") }
                }
                Label { text: dlg.product.unit || ""; color: Theme.textMuted }
            }

            Label { text: qsTr("Costo unitario") }
            AppTextField {
                tone: Theme.section("inventario")
                id: costField
                Layout.preferredWidth: 160
                placeholderText: qsTr("Opcional")
                inputMethodHints: Qt.ImhFormattedNumbersOnly
                onAccepted: dlg.trySave()
                HelpTip { text: qsTr("Lo que costó cada unidad en esta compra. Opcional; viene con el costo actual.") }
            }

            Item { width: 1; height: 1 }
            AppCheckBox {
                tone: Theme.section("inventario")
                id: updateCost
                text: qsTr("Actualizar el costo del producto")
                enabled: costField.text.trim() !== ""
                HelpTip { text: qsTr("Si está marcada, este costo pasa a ser el costo del producto y se usa en la ganancia de las ventas siguientes.") }
            }

            Label { text: qsTr("Proveedor / nota") }
            AppTextField {
                tone: Theme.section("inventario")
                id: noteField
                Layout.fillWidth: true
                maximumLength: 200
                onAccepted: dlg.trySave()
                HelpTip { text: qsTr("Proveedor, número de factura u otra nota. Opcional; sale en el historial.") }
            }
        }

        Label {
            Layout.fillWidth: true
            visible: dlg.qtyValue > 0
            text: qsTr("Quedará en stock: %1 %2").arg(fmt.qty(dlg.product.stockMilli + dlg.qtyValue)).arg(dlg.product.unit || "")
            color: Theme.success
        }

        Label {
            Layout.fillWidth: true
            visible: dlg.errorText !== ""
            text: dlg.errorText
            color: Theme.danger
            wrapMode: Text.Wrap
        }

        QuantityDoubt {
            Layout.fillWidth: true
            text: dlg.doubtText
            onConfirmed: dlg.trySave(true)
            onRejected: {
                dlg.doubtText = ""
                qtyField.forceActiveFocus()
                qtyField.selectAll()
            }
        }

        RowLayout {
            Layout.alignment: Qt.AlignRight
            AppButton { tone: Theme.section("inventario"); text: qsTr("Cancelar (Esc)"); onClicked: dlg.close() }
            PrimaryButton { tone: Theme.section("inventario"); iconName: "check"; text: qsTr("Registrar entrada (Enter)"); enabled: dlg.doubtText === ""; onClicked: dlg.trySave() }
        }
    }
}
