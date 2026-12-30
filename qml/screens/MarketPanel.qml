import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

// Configuracion de Mercado: comanda y envase.
Item {
    id: root

    property bool dirty: false
    property var containers: []
    property var printers: []

    function notify(message, isError) {
        var w = ApplicationWindow.window
        if (w && w.showToast)
            w.showToast(message, isError)
    }

    function load() {
        var s = marketCtrl.settings
        var choices = marketCtrl.containerChoices()
        containers = choices
        printers = [qsTr("La misma del ticket")].concat(ticketCtrl.printers)
        ticketCheck.checked = s.kitchenTicket === true
        var p = s.kitchenPrinter ? printers.indexOf(s.kitchenPrinter) : 0
        printerCombo.currentIndex = p > 0 ? p : 0
        var row = 0
        for (var i = 0; i < choices.length; ++i) {
            if (choices[i].id === s.containerProductId)
                row = i
        }
        containerCombo.currentIndex = row
        dirty = false
    }

    function save() {
        var r = marketCtrl.saveSettings({
            "kitchenTicket": ticketCheck.checked,
            "kitchenPrinter": printerCombo.currentIndex > 0 ? printers[printerCombo.currentIndex] : "",
            "containerProductId": containerCombo.currentIndex > 0 ? containers[containerCombo.currentIndex].id : 0
        })
        if (r.ok) {
            load()
            notify(qsTr("Configuración guardada."), false)
        } else {
            notify(r.error, true)
        }
    }

    onVisibleChanged: if (visible && app.marketEdition) load()

    Shortcut { sequence: "Ctrl+S"; enabled: root.visible; onActivated: root.save() }

    ColumnLayout {
        anchors.left: parent.left
        anchors.top: parent.top
        width: Theme.major(parent.width) + Theme.sp6
        spacing: Theme.sp3

        Label { text: qsTr("Comanda para quien elabora"); font.bold: true; font.pixelSize: Theme.fontSize + 1 }
        AppCheckBox {
            id: ticketCheck
            tone: Theme.section("configuracion")
            Layout.fillWidth: true
            text: qsTr("Imprimir la comanda al cobrar")
            onToggled: root.dirty = true
            HelpTip { text: qsTr("La comanda lleva el número del pedido, aquí o llevar, los productos de elaboración y la nota. Sin precios.") }
        }
        Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            color: ticketCtrl.usesPdf ? Theme.warning : Theme.textMuted
            text: ticketCtrl.usesPdf
                  ? qsTr("La salida del ticket es PDF: la comanda no se imprime sola. Usa la pantalla Pedidos o cambia la salida a impresora en «Negocio y ticket».")
                  : qsTr("Si no sale el papel, la venta queda guardada y se puede reimprimir desde Pedidos.")
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.sp3
            Label { text: qsTr("Impresora de comanda") }
            AppComboBox {
                id: printerCombo
                tone: Theme.section("configuracion")
                Layout.fillWidth: true
                model: root.printers
                onActivated: root.dirty = true
                HelpTip { text: qsTr("Puede ser otra impresora puesta donde se elabora.") }
            }
        }

        Rectangle { Layout.fillWidth: true; height: 1; color: Theme.border }

        Label { text: qsTr("Envase para llevar"); font.bold: true; font.pixelSize: Theme.fontSize + 1 }
        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.sp3
            Label { text: qsTr("Producto que se cobra como envase") }
            AppComboBox {
                id: containerCombo
                tone: Theme.section("configuracion")
                Layout.fillWidth: true
                model: root.containers
                textRole: "name"
                onActivated: root.dirty = true
                HelpTip { text: qsTr("Un producto cerrado (por ejemplo «Caja para pizza»). En Venta aparece el botón Envase, que añade 1. Nunca se añade solo.") }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.sp3
            PrimaryButton {
                tone: Theme.section("configuracion")
                iconName: "save"
                text: qsTr("Guardar (Ctrl+S)")
                focusPolicy: Qt.NoFocus
                onClicked: root.save()
            }
            Label { visible: root.dirty; text: qsTr("Cambios sin guardar"); color: Theme.warning }
        }
    }
}
