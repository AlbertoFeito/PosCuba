import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import PosCuba 1.0
import "../theme"
import "../components"

// QR de Transfermovil para que el cliente pague desde su telefono: transferencia o pago en linea.
// PosCuba no recibe aviso del banco: el cajero comprueba el pago antes de aceptarlo.
AppDialog {
    section: "venta"
    id: dlg
    scanSafe: true
    onAboutToShow: help.enter("transfermovil")
    onAboutToHide: help.leave("transfermovil")

    property string amount: ""
    property string kind: "transfer"
    readonly property var info: visible ? transfermovilCtrl.qr(kind, amount, saleCtrl.baseCurrency) : ({})
    signal paid(string amount, string reference)

    function openFor(amountText) {
        amount = amountText
        referenceField.text = ""
        if (kind === "transfer" && !transfermovilCtrl.hasTransfer)
            kind = "online"
        else if (kind === "online" && !transfermovilCtrl.hasOnline)
            kind = "transfer"
        open()
    }

    function accept() {
        if (info.ok !== true)
            return
        var reference = referenceField.text.trim()
        close()
        paid(amount, reference)
    }

    function cardText(card) {
        return (card || "").replace(/(\d{4})(?=\d)/g, "$1 ")
    }

    title: qsTr("Cobrar con Transfermóvil")
    modal: true
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(520, parent.width - 40)
    closePolicy: Popup.CloseOnEscape
    onOpened: referenceField.forceActiveFocus()

    Shortcut {
        sequence: "F8"
        enabled: dlg.visible && transfermovilCtrl.hasTransfer && transfermovilCtrl.hasOnline
        onActivated: dlg.kind = dlg.kind === "transfer" ? "online" : "transfer"
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            AppButton {
                tone: Theme.section("venta")
                Layout.fillWidth: true
                text: qsTr("Transferencia")
                visible: transfermovilCtrl.hasTransfer
                checkable: true
                autoExclusive: true
                checked: dlg.kind === "transfer"
                focusPolicy: Qt.NoFocus
                onClicked: dlg.kind = "transfer"
                HelpTip { text: qsTr("El cliente transfiere a la tarjeta del negocio. F8 cambia entre los dos QR.") }
            }
            AppButton {
                tone: Theme.section("venta")
                Layout.fillWidth: true
                text: qsTr("Pago en línea")
                visible: transfermovilCtrl.hasOnline
                checkable: true
                autoExclusive: true
                checked: dlg.kind === "online"
                focusPolicy: Qt.NoFocus
                onClicked: dlg.kind = "online"
                HelpTip { text: qsTr("El cliente paga al comercio contratado con ETECSA. F8 cambia entre los dos QR.") }
            }
            HelpButton { topic: "transfermovil" }
        }

        Label {
            Layout.alignment: Qt.AlignHCenter
            text: (dlg.info.amountText || "") + " " + saleCtrl.baseCurrency
            font.pixelSize: 32
            font.bold: true
        }

        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            // En pantallas bajas el QR se encoge para que quepan los botones.
            Layout.preferredWidth: Math.max(200, Math.min(330, dlg.parent.height - 410))
            Layout.preferredHeight: Layout.preferredWidth
            color: "#ffffff"
            border.color: Theme.border
            radius: Theme.radius
            QrItem {
                anchors.fill: parent
                anchors.margins: 2
                text: dlg.info.payload || ""
            }
        }

        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            visible: dlg.info.ok === true
            font.bold: true
            color: dlg.info.carriesAmount ? Theme.text : Theme.warning
            text: dlg.info.carriesAmount
                  ? qsTr("El QR ya lleva el importe. El cliente lo escanea y confirma.")
                  : qsTr("El cliente escanea el QR y escribe el importe: %1").arg(dlg.info.amountText || "")
        }
        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            color: Theme.textMuted
            visible: text !== ""
            text: dlg.kind === "transfer"
                  ? qsTr("Tarjeta %1 · Móvil %2").arg(dlg.cardText(dlg.info.card)).arg(dlg.info.phone || "")
                  : (dlg.info.provider ? qsTr("Proveedor %1").arg(dlg.info.provider) : "")
        }
        Label {
            Layout.fillWidth: true
            visible: dlg.info.ok === false
            text: dlg.info.error || ""
            color: Theme.danger
            wrapMode: Text.Wrap
        }

        Rectangle { Layout.fillWidth: true; height: 1; color: Theme.border }

        AppTextField {
            tone: Theme.section("venta")
            id: referenceField
            Layout.fillWidth: true
            placeholderText: qsTr("Nº de transacción (opcional)")
            maximumLength: 60
            onAccepted: dlg.accept()
            HelpTip { text: qsTr("Número que muestra el teléfono del cliente o el SMS que recibe el negocio. Sale en el ticket.") }
        }
        Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            color: Theme.textMuted
            font.pixelSize: Theme.fontSmall
            text: qsTr("PosCuba no recibe aviso del banco. Comprueba el SMS o la notificación del pago antes de aceptarlo.")
        }

        RowLayout {
            Layout.alignment: Qt.AlignRight
            AppButton { tone: Theme.section("venta"); text: qsTr("Volver (Esc)"); onClicked: dlg.close() }
            PrimaryButton {
                tone: Theme.section("venta")
                text: qsTr("Pago recibido (Enter)")
                enabled: dlg.info.ok === true
                onClicked: dlg.accept()
                HelpTip { text: qsTr("Pone el importe y el número en el cobro. Luego se confirma la venta.") }
            }
        }
    }
}
