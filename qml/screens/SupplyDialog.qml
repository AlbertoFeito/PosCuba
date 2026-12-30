import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

// Insumo de elaboracion (administrador): nombre, codigo, unidad, costo y aviso. No se vende.
AppDialog {
    section: "insumos"
    id: dlg
    scanSafe: true

    property int editingId: 0
    property int savedId: 0
    property string currentStock: ""
    property string errorText: ""
    property string helpTopic: "elaboracion"
    signal saved()

    function openNew() {
        editingId = 0
        currentStock = ""
        nameField.text = ""
        codeField.text = productCtrl.nextCode()
        unitCombo.currentIndex = 0
        costField.text = ""
        minField.text = ""
        errorText = ""
        open()
    }

    function openEdit(productId) {
        var p = productCtrl.get(productId)
        if (!p.id)
            return
        editingId = p.id
        currentStock = p.stock + " " + p.unit
        nameField.text = p.name
        codeField.text = p.code
        unitCombo.currentIndex = Math.max(0, productCtrl.units.indexOf(p.unit))
        costField.text = p.cost
        minField.text = p.minStock === "0" ? "" : p.minStock
        errorText = ""
        open()
    }

    function trySave() {
        var r = productCtrl.save({
            "id": editingId,
            "kind": "supply",
            "name": nameField.text,
            "code": codeField.text,
            "unit": unitCombo.currentText,
            "cost": costField.text,
            "minStock": minField.text
        })
        if (r.ok) {
            savedId = r.id
            close()
            saved()
        } else {
            errorText = r.error
        }
    }

    onAboutToShow: help.enter(helpTopic)
    onAboutToHide: help.leave(helpTopic)
    title: editingId ? qsTr("Editar insumo") : qsTr("Nuevo insumo")
    modal: true
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(560, parent.width - 40)
    closePolicy: Popup.CloseOnEscape
    onOpened: nameField.forceActiveFocus()

    Shortcut { sequence: "Ctrl+S"; enabled: dlg.visible; onActivated: dlg.trySave() }

    ColumnLayout {
        anchors.fill: parent
        spacing: Theme.sp3

        Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            color: Theme.textMuted
            text: qsTr("Se usa para elaborar (pan, arroz, queso…). Tiene su propia existencia y nunca se vende.")
        }
        GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: Theme.sp3
            rowSpacing: Theme.sp2

            Label { text: qsTr("Nombre *") }
            AppTextField {
                id: nameField
                tone: dlg.tone
                Layout.fillWidth: true
                maximumLength: 120
                onAccepted: dlg.trySave()
            }
            Label { text: qsTr("Código *") }
            AppTextField {
                id: codeField
                tone: dlg.tone
                Layout.fillWidth: true
                maximumLength: 32
                onAccepted: dlg.trySave()
                HelpTip { text: qsTr("Código interno para encontrarlo en compras e inventario. Sin espacios y único.") }
            }
            Label { text: qsTr("Unidad") }
            AppComboBox {
                id: unitCombo
                tone: dlg.tone
                Layout.preferredWidth: 140
                model: productCtrl.units
                HelpTip { text: qsTr("En qué se mide lo que sale para la cocina: unidades, libras, kilogramos, litros o metros.") }
            }
            Label { text: qsTr("Costo por unidad") }
            AppTextField {
                id: costField
                tone: dlg.tone
                Layout.preferredWidth: 200
                placeholderText: "0.00"
                inputMethodHints: Qt.ImhFormattedNumbersOnly
                onAccepted: dlg.trySave()
                HelpTip { text: qsTr("Las compras y lo que se trae del mercado lo actualizan solos.") }
            }
            Label { text: qsTr("Avisar cuando queden") }
            RowLayout {
                spacing: Theme.sp2
                AppTextField {
                    id: minField
                    tone: dlg.tone
                    Layout.preferredWidth: 200
                    placeholderText: qsTr("Sin alerta")
                    inputMethodHints: Qt.ImhFormattedNumbersOnly
                    onAccepted: dlg.trySave()
                }
                Label {
                    text: dlg.currentStock === "" ? "" : qsTr("Hay %1").arg(dlg.currentStock)
                    color: Theme.textMuted
                }
            }
        }
        Label {
            Layout.fillWidth: true
            visible: dlg.errorText !== ""
            text: dlg.errorText
            color: Theme.danger
            wrapMode: Text.Wrap
        }
        RowLayout {
            Layout.alignment: Qt.AlignRight
            spacing: Theme.sp2
            AppButton { tone: dlg.tone; text: qsTr("Cancelar (Esc)"); onClicked: dlg.close() }
            PrimaryButton { tone: dlg.tone; iconName: "save"; text: qsTr("Guardar (Ctrl+S)"); onClicked: dlg.trySave() }
        }
    }
}
