import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

// Crear o editar un proveedor.
AppDialog {
    section: "compras"
    id: dlg
    scanSafe: true
    onAboutToShow: help.enter("compras")
    onAboutToHide: help.leave("compras")

    property int supplierId: 0
    property int savedId: 0
    property string errorText: ""
    signal saved()

    function openNew() {
        supplierId = 0
        nameField.text = ""
        phoneField.text = ""
        noteField.text = ""
        errorText = ""
        open()
    }

    function openEdit(id) {
        var s = purchaseCtrl.supplier(id)
        if (!s.ok)
            return
        supplierId = id
        nameField.text = s.name
        phoneField.text = s.phone
        noteField.text = s.note
        errorText = ""
        open()
    }

    function save() {
        var r = purchaseCtrl.saveSupplier({
            "id": supplierId,
            "name": nameField.text,
            "phone": phoneField.text,
            "note": noteField.text
        })
        if (!r.ok) {
            errorText = r.error
            return
        }
        savedId = r.id
        close()
        saved()
    }

    title: supplierId > 0 ? qsTr("Editar proveedor") : qsTr("Nuevo proveedor")
    modal: true
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(520, parent.width - 40)
    closePolicy: Popup.CloseOnEscape
    onOpened: nameField.forceActiveFocus()

    Shortcut { sequence: "Ctrl+S"; enabled: dlg.visible; onActivated: dlg.save() }

    ColumnLayout {
        anchors.fill: parent
        spacing: Theme.spacing

        GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: Theme.spacing
            rowSpacing: 10

            Label { text: qsTr("Nombre *") }
            AppTextField {
                tone: Theme.section("compras")
                id: nameField
                Layout.fillWidth: true
                maximumLength: 80
                placeholderText: qsTr("Ej.: Distribuidora El Sol, Juan el del arroz")
                onAccepted: phoneField.forceActiveFocus()
                HelpTip { text: qsTr("A quién le compras. No se puede repetir.") }
            }
            Label { text: qsTr("Teléfono") }
            AppTextField {
                tone: Theme.section("compras")
                id: phoneField
                Layout.fillWidth: true
                maximumLength: 30
                inputMethodHints: Qt.ImhDialableCharactersOnly
                onAccepted: noteField.forceActiveFocus()
                HelpTip { text: qsTr("Para llamarlo cuando haga falta mercancía. Opcional.") }
            }
            Label { text: qsTr("Nota") }
            AppTextField {
                tone: Theme.section("compras")
                id: noteField
                Layout.fillWidth: true
                maximumLength: 200
                placeholderText: qsTr("Qué vende, días que reparte, cuenta bancaria…")
                onAccepted: dlg.save()
            }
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
            PrimaryButton { tone: Theme.section("compras"); iconName: "save"; text: qsTr("Guardar (Ctrl+S)"); onClicked: dlg.save() }
        }
    }
}
