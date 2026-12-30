import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

// Ajuste de stock: se indica el stock real contado y el motivo.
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

    readonly property real countedValue: fmt.parseQty(countedField.text)
    readonly property real diff: countedValue - (product.stockMilli || 0)

    readonly property bool loss: inventoryCtrl.lossReasons.indexOf(reasonCombo.currentText) >= 0

    function openFor(p) {
        product = p
        countedField.text = ""
        reasonCombo.currentIndex = 0
        noteField.text = ""
        errorText = ""
        doubtText = ""
        open()
    }

    function trySave(confirmed) {
        var r = inventoryCtrl.adjust({
            "productId": product.id,
            "counted": countedField.text,
            "reason": reasonCombo.currentText,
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
                countedField.forceActiveFocus()
                countedField.selectAll()
            }
        }
    }

    title: qsTr("Ajuste de stock")
    modal: true
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(560, parent.width - 40)
    closePolicy: Popup.CloseOnEscape
    onOpened: countedField.forceActiveFocus()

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
            text: qsTr("Stock en el sistema: %1 %2").arg(dlg.product.stockNegative ? "-" + dlg.product.stockText : dlg.product.stockText)
                                                    .arg(dlg.product.unit || "")
            color: Theme.textMuted
        }

        GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: Theme.spacing
            rowSpacing: 10

            Label { text: qsTr("Stock contado *") }
            RowLayout {
                AppTextField {
                    tone: Theme.section("inventario")
                    id: countedField
                    Layout.preferredWidth: 160
                    inputMethodHints: Qt.ImhFormattedNumbersOnly
                    color: text !== "" && dlg.countedValue < 0 ? Theme.danger : Theme.text
                    onTextChanged: dlg.doubtText = ""
                    onAccepted: dlg.trySave()
                    HelpTip { text: qsTr("La cantidad REAL que hay ahora, no la diferencia. El programa calcula cuánto sube o baja.") }
                }
                Label { text: dlg.product.unit || ""; color: Theme.textMuted }
            }

            Label { text: qsTr("Motivo *") }
            AppComboBox {
                tone: Theme.section("inventario")
                id: reasonCombo
                Layout.preferredWidth: 260
                model: inventoryCtrl.adjustReasons
                HelpTip { text: qsTr("Por qué cambia el stock. Queda en el historial. Merma y Rotura o vencido se restan de la ganancia.") }
            }

            Label { text: qsTr("Nota") }
            AppTextField {
                tone: Theme.section("inventario")
                id: noteField
                Layout.fillWidth: true
                maximumLength: 200
                placeholderText: qsTr("Opcional")
                onAccepted: dlg.trySave()
                HelpTip { text: qsTr("Detalle adicional. Opcional.") }
            }
        }

        Label {
            Layout.fillWidth: true
            visible: countedField.text !== "" && dlg.countedValue >= 0
            text: dlg.diff === 0 ? qsTr("Sin diferencia.")
                                 : qsTr("Diferencia: %1%2 %3").arg(dlg.diff > 0 ? "+" : "-")
                                                             .arg(fmt.qty(Math.abs(dlg.diff)))
                                                             .arg(dlg.product.unit || "")
            color: dlg.diff < 0 ? Theme.danger : (dlg.diff > 0 ? Theme.success : Theme.textMuted)
            font.bold: true
        }

        Label {
            Layout.fillWidth: true
            visible: countedField.text !== "" && dlg.countedValue >= 0 && dlg.diff !== 0 && (dlg.loss || dlg.diff < 0)
            text: !dlg.loss ? qsTr("No cambia la ganancia. Si se rompió o se venció, elige ese motivo.")
                            : dlg.diff < 0 ? qsTr("Es una pérdida: su costo se resta de la ganancia en Reportes.")
                                           : qsTr("Corrige una pérdida anotada antes: su costo vuelve a la ganancia.")
            color: dlg.loss && dlg.diff < 0 ? Theme.warning : Theme.textMuted
            wrapMode: Text.Wrap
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
                countedField.forceActiveFocus()
                countedField.selectAll()
            }
        }

        RowLayout {
            Layout.alignment: Qt.AlignRight
            AppButton { tone: Theme.section("inventario"); text: qsTr("Cancelar (Esc)"); onClicked: dlg.close() }
            PrimaryButton { tone: Theme.section("inventario"); text: qsTr("Aplicar ajuste (Enter)"); enabled: dlg.doubtText === ""; onClicked: dlg.trySave() }
        }
    }
}
