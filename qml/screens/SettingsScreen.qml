import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

// Configuracion: datos del negocio, impresora y ticket.
Item {
    id: root

    property bool dirty: false
    readonly property bool market: app.marketEdition === true
    readonly property string helpTopic: tabs.currentIndex === 1 ? "monedas" : tabs.currentIndex === 2 ? "transfermovil" : "configuracion"

    function notify(message, isError) {
        var w = ApplicationWindow.window
        if (w && w.showToast)
            w.showToast(message, isError)
    }

    function values() {
        return {
            "businessName": nameField.text,
            "businessAddress": addressField.text,
            "businessPhone": phoneField.text,
            "ticketFooter": footerField.text,
            "printerName": printerCombo.currentIndex <= 0 ? "" : printerCombo.currentText,
            "paperWidth": paper80.checked ? 80 : 58,
            "autoPrint": autoPrint.checked,
            "output": outputPrinter.checked ? "printer" : "pdf"
        }
    }

    function load() {
        var s = ticketCtrl.settings
        nameField.text = s.businessName || ""
        addressField.text = s.businessAddress || ""
        phoneField.text = s.businessPhone || ""
        footerField.text = s.ticketFooter || ""
        paper80.checked = s.paperWidth === 80
        paper58.checked = s.paperWidth !== 80
        autoPrint.checked = s.autoPrint === true
        outputPrinter.checked = s.output === "printer"
        outputPdf.checked = s.output !== "printer"
        var idx = printerModel().indexOf(s.printerName || "")
        printerCombo.currentIndex = (s.printerName && idx > 0) ? idx : 0
        dirty = false
    }

    function printerModel() {
        var list = [qsTr("Predeterminada del sistema") + (ticketCtrl.defaultPrinter !== "" ? " (" + ticketCtrl.defaultPrinter + ")" : "")]
        return list.concat(ticketCtrl.printers)
    }

    function save() {
        var r = ticketCtrl.saveSettings(values())
        if (r.ok) {
            dirty = false
            notify(qsTr("Configuración guardada."), false)
        } else {
            notify(r.error, true)
        }
        return r.ok
    }

    onVisibleChanged: if (visible) { ticketCtrl.refreshPrinters(); load() }

    Shortcut { sequence: "Ctrl+S"; enabled: root.visible && tabs.currentIndex === 0; onActivated: root.save() }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 12

        ScreenHeader {
            Layout.fillWidth: true
            section: "configuracion"
            title: qsTr("Configuración")
            subtitle: root.market ? qsTr("Negocio, ticket, monedas, Transfermóvil y Mercado")
                                  : qsTr("Negocio, ticket, monedas y Transfermóvil")
            HelpButton { topic: root.helpTopic }
        }

        AppTabBar {
            id: tabs
            Layout.fillWidth: true
            AppTabButton { tone: Theme.section("configuracion"); text: qsTr("Negocio y ticket"); focusPolicy: Qt.NoFocus }
            AppTabButton { tone: Theme.section("configuracion"); text: qsTr("Monedas y tasas"); focusPolicy: Qt.NoFocus }
            AppTabButton { tone: Theme.section("configuracion"); text: qsTr("Transfermóvil"); focusPolicy: Qt.NoFocus }
            // La edicion no cambia mientras el programa esta abierto.
            Repeater {
                model: root.market ? 1 : 0
                AppTabButton { tone: Theme.section("configuracion"); text: qsTr("Mercado"); focusPolicy: Qt.NoFocus }
            }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: tabs.currentIndex

            Item {
                RowLayout {
                    anchors.fill: parent
                    spacing: 20

                    Flickable {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        contentHeight: form.implicitHeight
                        clip: true
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: ScrollBar { }

                        ColumnLayout {
                            id: form
                            width: parent.width
                            spacing: 14

                            Label { text: qsTr("Negocio"); font.bold: true; font.pixelSize: Theme.fontSize + 1 }
                            GridLayout {
                                Layout.fillWidth: true
                                columns: 2
                                columnSpacing: Theme.spacing
                                rowSpacing: 10
                                Label { text: qsTr("Nombre *") }
                                AppTextField { tone: Theme.section("configuracion"); id: nameField; Layout.fillWidth: true; maximumLength: 80; onTextEdited: root.dirty = true; HelpTip { text: qsTr("Nombre del negocio. Sale en la cabecera del ticket. Obligatorio.") } }
                                Label { text: qsTr("Dirección") }
                                AppTextField { tone: Theme.section("configuracion"); id: addressField; Layout.fillWidth: true; maximumLength: 160; onTextEdited: root.dirty = true; HelpTip { text: qsTr("Dirección del negocio para el ticket. Opcional.") } }
                                Label { text: qsTr("Teléfono") }
                                AppTextField { tone: Theme.section("configuracion"); id: phoneField; Layout.fillWidth: true; maximumLength: 40; onTextEdited: root.dirty = true; HelpTip { text: qsTr("Teléfono de contacto para el ticket. Opcional.") } }
                            }

                            Rectangle { Layout.fillWidth: true; height: 1; color: Theme.border }

                            Label { text: qsTr("Ticket e impresora"); font.bold: true; font.pixelSize: Theme.fontSize + 1 }
                            GridLayout {
                                Layout.fillWidth: true
                                columns: 2
                                columnSpacing: Theme.spacing
                                rowSpacing: 10

                                Label { text: qsTr("Salida del ticket") }
                                GridLayout {
                                    columns: Theme.compact ? 1 : 2
                                    rowSpacing: 2
                                    AppRadioButton { tone: Theme.section("configuracion"); id: outputPdf; text: qsTr("PDF diario (una venta por hoja)"); checked: true; onToggled: root.dirty = true; HelpTip { text: qsTr("Sin impresora: todos los tickets del día van a un PDF en Documentos\\PosCuba\\Tickets, una venta por hoja.") } }
                                    AppRadioButton { tone: Theme.section("configuracion"); id: outputPrinter; text: qsTr("Impresora"); onToggled: root.dirty = true; HelpTip { text: qsTr("Imprime cada ticket en la impresora de tickets elegida abajo.") } }
                                }

                                Label { text: qsTr("Impresora"); enabled: outputPrinter.checked }
                                RowLayout {
                                    Layout.fillWidth: true
                                    enabled: outputPrinter.checked
                                    AppComboBox {
                                        tone: Theme.section("configuracion")
                                        id: printerCombo
                                        Layout.fillWidth: true
                                        model: root.printerModel()
                                        onActivated: root.dirty = true
                                        HelpTip { text: qsTr("Impresora con driver de Windows. «Predeterminada del sistema» usa la que Windows tiene por defecto.") }
                                    }
                                    AppButton {
                                        tone: Theme.section("configuracion")
                                        iconName: "refresh"
                                        text: qsTr("Actualizar")
                                        onClicked: {
                                            var current = printerCombo.currentText
                                            ticketCtrl.refreshPrinters()
                                            var idx = root.printerModel().indexOf(current)
                                            printerCombo.currentIndex = idx > 0 ? idx : 0
                                        }
                                        HelpTip { text: qsTr("Vuelve a buscar impresoras (si conectaste una con el programa abierto).") }
                                    }
                                }

                                Label { text: qsTr("Ancho del papel") }
                                GridLayout {
                                    columns: Theme.compact ? 1 : 2
                                    rowSpacing: 2
                                    AppRadioButton { tone: Theme.section("configuracion"); id: paper58; text: qsTr("58 mm (32 caracteres)"); checked: true; onToggled: root.dirty = true; HelpTip { text: qsTr("Rollo de 58 mm: 32 caracteres por línea.") } }
                                    AppRadioButton { tone: Theme.section("configuracion"); id: paper80; text: qsTr("80 mm (48 caracteres)"); onToggled: root.dirty = true; HelpTip { text: qsTr("Rollo de 80 mm: 48 caracteres por línea.") } }
                                }

                                Label { text: qsTr("Al cobrar") }
                                AppCheckBox {
                                    tone: Theme.section("configuracion")
                                    id: autoPrint
                                    Layout.fillWidth: true
                                    text: outputPrinter.checked ? qsTr("Imprimir el ticket automáticamente")
                                                                : qsTr("Agregar cada venta al PDF del día automáticamente")
                                    onToggled: root.dirty = true
                                    HelpTip { text: qsTr("Valor inicial de la casilla de ticket en la ventana de cobro. Se puede cambiar en cada venta.") }
                                }

                                Label { text: qsTr("Pie del ticket"); Layout.alignment: Qt.AlignTop }
                                AppTextArea {
                                    tone: Theme.section("configuracion")
                                    id: footerField
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 70
                                    placeholderText: qsTr("¡Gracias por su compra!")
                                    wrapMode: TextArea.Wrap
                                    onTextChanged: if (activeFocus) root.dirty = true
                                    HelpTip { text: qsTr("Texto al final del ticket: agradecimiento, horario, número de cuenta para transferencias…") }
                                }
                            }

                            Label {
                                Layout.fillWidth: true
                                wrapMode: Text.Wrap
                                color: Theme.textMuted
                                font.pixelSize: Theme.fontSmall
                                text: qsTr("Se usa el driver de Windows de la impresora térmica. Si el ticket sale cortado o con márgenes, "
                                           + "revisa en las propiedades de la impresora el tamaño de papel (rollo de 58 u 80 mm). "
                                           + "Los PDF se guardan en %1.").arg(ticketCtrl.pdfFolder)
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                PrimaryButton { tone: Theme.section("configuracion"); iconName: "save"; text: qsTr("Guardar (Ctrl+S)"); onClicked: root.save(); HelpTip { text: qsTr("Guarda los cambios de esta pestaña.") } }
                                AppButton {
                                    tone: Theme.section("configuracion")
                                    iconName: "print"
                                    text: qsTr("Imprimir prueba")
                                    visible: outputPrinter.checked
                                    onClicked: {
                                        if (root.dirty && !root.save())
                                            return
                                        var r = ticketCtrl.printTest()
                                        root.notify(r.ok ? qsTr("Ticket de prueba enviado.") : r.error, !r.ok)
                                    }
                                    HelpTip { text: qsTr("Imprime un ticket de ejemplo para revisar el ancho y los márgenes.") }
                                }
                                AppButton {
                                    tone: Theme.section("configuracion")
                                    iconName: "download"
                                    text: qsTr("PDF de prueba")
                                    onClicked: {
                                        if (root.dirty && !root.save())
                                            return
                                        var r = ticketCtrl.exportTestPdf()
                                        if (r.ok) {
                                            root.notify(qsTr("PDF guardado en %1").arg(r.path), false)
                                            ticketCtrl.openFolder("")
                                        } else {
                                            root.notify(r.error, true)
                                        }
                                    }
                                    HelpTip { text: qsTr("Guarda un ticket de ejemplo en PDF y abre la carpeta.") }
                                }
                                Item { Layout.fillWidth: true }
                                Label { visible: root.dirty; text: qsTr("Cambios sin guardar"); color: Theme.warning }
                            }
                        }
                    }

                    // Vista previa en vivo
                    ColumnLayout {
                        Layout.fillHeight: true
                        Layout.preferredWidth: previewBox.width
                        spacing: 8
                        Label { text: qsTr("Vista previa"); font.bold: true; HelpTip { text: qsTr("Así sale el ticket con los datos escritos. Cambia mientras escribes.") } }
                        Rectangle {
                            id: previewBox
                            width: preview.implicitWidth + 32
                            Layout.fillHeight: true
                            color: "#ffffff"
                            border.color: Theme.border
                            radius: Theme.radius
                            clip: true
                            Text {
                                id: preview
                                x: 16
                                y: 16
                                color: "#111111"
                                font.family: ticketCtrl.monoFamily
                                font.pixelSize: paper80.checked ? 11 : 13
                                text: ticketCtrl.previewSample({
                                    "businessName": nameField.text,
                                    "businessAddress": addressField.text,
                                    "businessPhone": phoneField.text,
                                    "ticketFooter": footerField.text,
                                    "paperWidth": paper80.checked ? 80 : 58
                                })
                            }
                        }
                    }
                }
            }

            CurrenciesPanel { }
            TransfermovilPanel { }

            MarketPanel { }
        }
    }
}
