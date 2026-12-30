import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import PosCuba 1.0
import "../theme"
import "../components"

// Configuracion de los QR de Transfermovil.
Item {
    id: root

    property bool dirty: false
    property string onlineRaw: ""
    property string unknownContent: ""
    property string readMessage: ""
    property bool readError: false
    readonly property bool rawHasAmount: onlineRaw !== "" && transfermovilCtrl.hasAmountField(onlineRaw)

    // Lectura con el foco en un campo protegido: no se escribe nada y se avisa.
    function scanRead(code) {
        notify(qsTr("Se leyó el código %1. Guarda o cancela antes de escanear otro.").arg(code), true)
    }

    function notify(message, isError) {
        var w = ApplicationWindow.window
        if (w && w.showToast)
            w.showToast(message, isError)
    }

    function load() {
        var s = transfermovilCtrl.settings
        cardField.text = s.card || ""
        phoneField.text = s.phone || ""
        providerField.text = s.provider || ""
        onlineRaw = s.onlineRaw || ""
        amountCheck.checked = s.onlineWithAmount !== false
        unknownContent = ""
        readMessage = ""
        dirty = false
    }

    function save() {
        var r = transfermovilCtrl.saveSettings({
            "card": cardField.text,
            "phone": phoneField.text,
            "provider": providerField.text,
            "onlineRaw": onlineRaw,
            "onlineWithAmount": amountCheck.checked
        })
        if (r.ok) {
            load()
            notify(qsTr("Configuración guardada."), false)
        } else {
            notify(r.error, true)
        }
    }

    // Resultado de leer un QR que el negocio ya tiene.
    function useRead(r) {
        unknownContent = ""
        readError = false
        if (!r.ok) {
            readError = true
            readMessage = r.error
        } else if (r.kind === "transfer") {
            cardField.text = r.card
            phoneField.text = r.phone
            dirty = true
            readMessage = qsTr("QR de transferencia leído. Revisa la tarjeta y el móvil, y guarda.")
        } else if (r.kind === "online") {
            onlineRaw = r.content
            providerField.text = r.provider
            dirty = true
            readMessage = qsTr("QR de pago en línea leído. Revisa el proveedor y guarda.")
        } else {
            readError = true
            unknownContent = r.content
            readMessage = qsTr("Este QR no tiene un formato conocido de Transfermóvil: «%1»").arg(r.content.substring(0, 160))
        }
    }

    onVisibleChanged: if (visible) load()

    Shortcut { sequence: "Ctrl+S"; enabled: root.visible; onActivated: root.save() }

    Flickable {
        anchors.fill: parent
        contentHeight: form.implicitHeight
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar { }

        ColumnLayout {
            id: form
            width: Math.min(parent.width - 16, 820)
            spacing: 14

            Label { text: qsTr("QR de Transfermóvil"); font.pixelSize: Theme.fontLarge; font.bold: true }
            Label {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                color: Theme.textMuted
                text: qsTr("Con estos datos aparece el botón QR en la ventana de cobro. Rellena uno de los dos tipos, o los dos. "
                           + "Antes de usarlos con clientes, haz un pago pequeño de prueba con cada QR.")
            }

            Label { text: qsTr("Transferencia"); font.bold: true; font.pixelSize: Theme.fontSize + 1 }
            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: Theme.spacing
                rowSpacing: 10
                Label { text: qsTr("Número de tarjeta"); Layout.preferredWidth: 160 }
                AppTextField {
                    tone: Theme.section("configuracion")
                    id: cardField
                    scanSafe: true
                    Layout.fillWidth: true
                    maximumLength: 24
                    placeholderText: "0000 0000 0000 0000"
                    onTextEdited: root.dirty = true
                    HelpTip { text: qsTr("Tarjeta donde el negocio recibe las transferencias: 16 dígitos.") }
                }
                Label { text: qsTr("Móvil a confirmar") }
                AppTextField {
                    tone: Theme.section("configuracion")
                    id: phoneField
                    scanSafe: true
                    Layout.fillWidth: true
                    maximumLength: 16
                    placeholderText: "50000000"
                    onTextEdited: root.dirty = true
                    HelpTip { text: qsTr("Móvil del negocio que recibe el SMS de cada transferencia: 8 dígitos.") }
                }
            }

            Rectangle { Layout.fillWidth: true; height: 1; color: Theme.border }

            Label { text: qsTr("Pago en línea"); font.bold: true; font.pixelSize: Theme.fontSize + 1 }
            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: Theme.spacing
                rowSpacing: 10
                Label { text: qsTr("Número de proveedor"); Layout.preferredWidth: 160 }
                AppTextField {
                    tone: Theme.section("configuracion")
                    id: providerField
                    scanSafe: true
                    Layout.fillWidth: true
                    maximumLength: 20
                    enabled: root.onlineRaw === ""
                    onTextEdited: root.dirty = true
                    HelpTip { text: qsTr("Número del comercio en el contrato de pago en línea con ETECSA.") }
                }
                Label { text: qsTr("QR oficial") }
                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                        color: root.onlineRaw !== "" ? Theme.success : Theme.textMuted
                        text: root.onlineRaw !== "" ? qsTr("Cargado") : qsTr("Sin cargar (recomendado cargarlo abajo)")
                    }
                    AppButton {
                        tone: Theme.section("configuracion")
                        kind: "dangerOutline"
                        text: qsTr("Quitar")
                        visible: root.onlineRaw !== ""
                        onClicked: { root.onlineRaw = ""; root.dirty = true }
                        HelpTip { text: qsTr("Deja de usar el QR oficial. El QR se arma con el número de proveedor.") }
                    }
                }
                Item { width: 1; height: 1; visible: root.rawHasAmount }
                AppCheckBox {
                    tone: Theme.section("configuracion")
                    id: amountCheck
                    visible: root.rawHasAmount
                    text: qsTr("Poner el importe de cada venta en el QR")
                    onToggled: root.dirty = true
                    HelpTip { text: qsTr("Si Transfermóvil no acepta el QR con importe, desmárcalo: se muestra el oficial sin cambios.") }
                }
            }

            Rectangle { Layout.fillWidth: true; height: 1; color: Theme.border }

            Label { text: qsTr("Cargar un QR que ya tienes"); font.bold: true; font.pixelSize: Theme.fontSize + 1 }
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: loadBox.implicitHeight + 24
                color: dropArea.containsDrag ? Theme.selection : Theme.surfaceAlt
                border.color: dropArea.containsDrag ? Theme.section("configuracion") : Theme.border
                radius: Theme.radius

                DropArea {
                    id: dropArea
                    anchors.fill: parent
                    onDropped: function (drop) {
                        if (drop.hasUrls) {
                            drop.accept()
                            root.useRead(transfermovilCtrl.readFile(drop.urls[0].toString()))
                        }
                    }
                }
                ColumnLayout {
                    id: loadBox
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.margins: 12
                    spacing: 8
                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            Layout.fillWidth: true
                            wrapMode: Text.Wrap
                            text: qsTr("Arrastra aquí la foto o captura del QR, o cópiala y pulsa Pegar. El programa detecta de qué tipo es.")
                        }
                        AppButton {
                            tone: Theme.section("configuracion")
                            text: qsTr("Pegar")
                            onClicked: root.useRead(transfermovilCtrl.readClipboard())
                            HelpTip { text: qsTr("Lee el QR de una imagen copiada, de un archivo copiado en el Explorador o de su texto.") }
                        }
                    }
                    Label {
                        Layout.fillWidth: true
                        visible: root.readMessage !== ""
                        wrapMode: Text.WrapAnywhere
                        textFormat: Text.PlainText
                        text: root.readMessage
                        color: root.readError ? Theme.danger : Theme.success
                    }
                    AppButton {
                        tone: Theme.section("configuracion")
                        visible: root.unknownContent !== ""
                        text: qsTr("Usarlo igual como pago en línea")
                        onClicked: {
                            root.onlineRaw = root.unknownContent
                            providerField.text = ""
                            root.unknownContent = ""
                            root.readError = false
                            root.readMessage = qsTr("Se mostrará tal cual, sin importe. Guarda y haz un pago de prueba.")
                            root.dirty = true
                        }
                        HelpTip { text: qsTr("Muestra ese mismo QR al cobrar, sin cambiarlo. El cliente escribe el importe.") }
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                PrimaryButton { tone: Theme.section("configuracion"); iconName: "save"; text: qsTr("Guardar (Ctrl+S)"); onClicked: root.save(); HelpTip { text: qsTr("Guarda los cambios de esta pestaña.") } }
                Item { Layout.fillWidth: true }
                Label { visible: root.dirty; text: qsTr("Cambios sin guardar"); color: Theme.warning }
            }
        }
    }
}
