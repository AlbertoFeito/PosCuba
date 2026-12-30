import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

// Pago a un proveedor de lo que se le debe.
AppDialog {
    section: "compras"
    id: dlg
    scanSafe: true
    onAboutToShow: help.enter("compras")
    onAboutToHide: help.leave("compras")

    property var supplier: ({})
    property string errorText: ""
    property string resultText: ""
    signal paid()

    function openFor(id) {
        supplier = purchaseCtrl.supplier(id)
        if (!supplier.ok)
            return
        amountField.text = supplier.balance > 0 ? fmt.money(supplier.balance) : ""
        if (cashCtrl.isOpen)
            tillRadio.checked = true
        else
            transferRadio.checked = true
        noteField.text = ""
        errorText = ""
        open()
    }

    function save() {
        var method = tillRadio.checked ? "till" : transferRadio.checked ? "transfer" : "other"
        var r = purchaseCtrl.registerPayment(supplier.id, amountField.text, method, noteField.text)
        if (!r.ok) {
            errorText = r.error
            return
        }
        resultText = qsTr("Pago de %1 a %2 registrado. Ahora le debemos %3.").arg(r.amountText).arg(supplier.name).arg(r.balanceText)
        close()
        paid()
    }

    title: qsTr("Pagar al proveedor")
    modal: true
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(520, parent.width - 40)
    closePolicy: Popup.CloseOnEscape
    onOpened: { amountField.forceActiveFocus(); amountField.selectAll() }

    Shortcut { sequence: "Ctrl+S"; enabled: dlg.visible; onActivated: dlg.save() }

    ColumnLayout {
        anchors.fill: parent
        spacing: Theme.spacing

        Label { text: dlg.supplier.name || ""; font.bold: true; font.pixelSize: Theme.fontSize + 2 }
        Label { text: qsTr("Le debemos: %1 %2").arg(dlg.supplier.balanceText || "").arg(saleCtrl.baseCurrency); color: Theme.textMuted }

        GridLayout {
            columns: 2
            columnSpacing: Theme.spacing
            rowSpacing: 10
            Label { text: qsTr("Importe") }
            AppTextField {
                tone: Theme.section("compras")
                id: amountField
                Layout.preferredWidth: 200
                font.pixelSize: Theme.fontSize + 4
                inputMethodHints: Qt.ImhFormattedNumbersOnly
                onAccepted: dlg.save()
                HelpTip { text: qsTr("Lo que pagas ahora. Viene con toda la deuda; cámbialo si pagas solo una parte.") }
            }
            Label { text: qsTr("Sale de"); Layout.alignment: Qt.AlignTop; Layout.topMargin: 8 }
            ColumnLayout {
                spacing: 0
                AppRadioButton {
                    tone: Theme.section("compras")
                    id: tillRadio
                    text: qsTr("Efectivo de la caja")
                    enabled: cashCtrl.isOpen
                    HelpTip { text: qsTr("Sale de la gaveta: se registra un retiro en la caja abierta.") }
                }
                AppRadioButton {
                    tone: Theme.section("compras")
                    id: transferRadio
                    text: qsTr("Transferencia")
                    HelpTip { text: qsTr("No toca la caja.") }
                }
                AppRadioButton {
                    tone: Theme.section("compras")
                    id: otherRadio
                    text: qsTr("Otro dinero")
                    HelpTip { text: qsTr("Dinero que no está en la gaveta (del dueño, guardado aparte). No toca la caja.") }
                }
            }
            Label { text: qsTr("Nota") }
            AppTextField {
                tone: Theme.section("compras")
                id: noteField
                Layout.preferredWidth: 300
                maximumLength: 120
                placeholderText: qsTr("Opcional")
                onAccepted: dlg.save()
            }
        }

        Label {
            Layout.preferredWidth: 480
            visible: !cashCtrl.isOpen
            text: qsTr("La caja está cerrada: para pagar con efectivo de la gaveta, ábrela primero.")
            color: Theme.textMuted
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.Wrap
        }

        Label {
            Layout.preferredWidth: 480
            visible: dlg.errorText !== ""
            text: dlg.errorText
            color: Theme.danger
            wrapMode: Text.Wrap
        }

        RowLayout {
            Layout.alignment: Qt.AlignRight
            AppButton { tone: Theme.section("compras"); text: qsTr("Cancelar (Esc)"); onClicked: dlg.close() }
            PrimaryButton { tone: Theme.section("compras"); iconName: "check"; text: qsTr("Registrar pago (Enter)"); onClicked: dlg.save() }
        }
    }
}
