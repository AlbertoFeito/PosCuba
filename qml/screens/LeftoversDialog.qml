import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

// Merma: lo que se boto de cada producto; el resto queda para manana.
// openForClose() se usa antes de cerrar la caja y emite proceed() para seguir al cierre.
AppDialog {
    section: "elaboracion"
    id: dlg
    scanSafe: true

    property bool closing: false
    property var items: []
    property var texts: ({})     // id -> texto "se boto"
    property int revision: 0     // para recalcular los totales en vivo
    property string errorText: ""
    signal proceed()

    function open_(forClose) {
        closing = forClose
        texts = {}
        errorText = ""
        reasonField.text = ""
        items = marketCtrl.leftovers()
        revision++
        open()
    }
    function openNew() { open_(false) }
    function openForClose() { open_(true) }

    function number(text) {
        var n = Number(String(text || "0").trim().replace(",", "."))
        return isNaN(n) || n < 0 ? 0 : n
    }
    function rounded(n) { return Math.round(n * 1000) / 1000 }
    function setText(id, text) {
        texts[id] = text
        errorText = ""
        revision++
    }
    function remaining() {
        var sum = 0
        for (var i = 0; i < items.length; ++i)
            sum += Math.max(0, number(items[i].portionsText) - number(texts[items[i].id]))
        return rounded(sum)
    }

    // Guarda la merma; devuelve false si hay un error.
    function save() {
        var list = []
        for (var i = 0; i < items.length; ++i)
            list.push({ "id": items[i].id, "qtyText": texts[items[i].id] || "", "reason": reasonField.text })
        var r = marketCtrl.registerWaste(list)
        if (!r.ok) {
            errorText = r.error
            return false
        }
        if (r.count > 0) {
            var w = ApplicationWindow.window
            if (w && w.showToast)
                w.showToast(qsTr("Merma anotada."), false)
        }
        return true
    }

    function saveAndContinue() {
        if (!save())
            return
        var next = closing
        close()
        if (next)
            proceed()
    }

    onAboutToShow: help.enter("elaboracion")
    onAboutToHide: help.leave("elaboracion")
    title: closing ? qsTr("Antes de cerrar: lo que sobró") : qsTr("Registrar merma")
    modal: true
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(680, parent.width - 40)
    closePolicy: Popup.CloseOnEscape

    ColumnLayout {
        anchors.fill: parent
        spacing: Theme.sp3

        Rectangle {
            visible: dlg.closing && marketCtrl.pendingCount > 0
            Layout.fillWidth: true
            Layout.preferredHeight: 38
            radius: Theme.radius
            color: Theme.tint(Theme.warning, 0.18)
            border.color: Theme.warning
            Row {
                anchors.centerIn: parent
                spacing: Theme.sp2
                AppIcon { name: "alert"; size: 18; anchors.verticalCenter: parent.verticalCenter }
                Label {
                    text: marketCtrl.pendingCount === 1 ? qsTr("Hay 1 pedido sin entregar.")
                                                        : qsTr("Hay %1 pedidos sin entregar.").arg(marketCtrl.pendingCount)
                    font.bold: true
                }
            }
        }

        Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            color: Theme.textMuted
            text: dlg.items.length > 0 ? qsTr("Escribe lo que se botó de cada uno (vacío = nada). Lo demás queda para mañana.")
                                       : qsTr("No quedan raciones de ningún producto.")
        }

        ListView {
            id: rows
            visible: dlg.items.length > 0
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(dlg.items.length * 46, 230)
            clip: true
            model: dlg.items
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar { }

            delegate: Rectangle {
                width: rows.width
                height: 46
                color: index % 2 ? Theme.surfaceAlt : Theme.surface
                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: Theme.sp3
                    anchors.rightMargin: Theme.sp3
                    spacing: Theme.sp2
                    Label { Layout.fillWidth: true; text: modelData.name; elide: Text.ElideRight }
                    Label { text: qsTr("quedan %1").arg(modelData.portionsText); color: Theme.textMuted }
                    Label { text: qsTr("Se botó") }
                    AppTextField {
                        id: field
                        tone: Theme.section("elaboracion")
                        Layout.preferredWidth: 80
                        horizontalAlignment: Text.AlignRight
                        placeholderText: "0"
                        inputMethodHints: Qt.ImhFormattedNumbersOnly
                        Component.onCompleted: text = dlg.texts[modelData.id] || ""
                        onTextChanged: dlg.setText(modelData.id, text)
                        color: dlg.number(text) > dlg.number(modelData.portionsText) ? Theme.danger : Theme.text
                        onAccepted: dlg.saveAndContinue()
                    }
                    AppButton {
                        kind: "dangerOutline"
                        text: qsTr("Botar todo")
                        focusPolicy: Qt.NoFocus
                        onClicked: field.text = modelData.portionsText
                    }
                }
            }
        }

        Label {
            visible: dlg.items.length > 0
            text: {
                dlg.revision
                return qsTr("Quedan para mañana: %1").arg(dlg.remaining())
            }
            font.pixelSize: Theme.fontMedium
            font.bold: true
            color: Theme.section("elaboracion")
        }

        AppTextField {
            id: reasonField
            visible: dlg.items.length > 0
            tone: Theme.section("elaboracion")
            Layout.fillWidth: true
            maximumLength: 120
            placeholderText: qsTr("Motivo (opcional): se quemó, se venció…")
        }

        Label {
            Layout.fillWidth: true
            visible: dlg.errorText !== ""
            text: dlg.errorText
            color: Theme.danger
            wrapMode: Text.Wrap
        }

        Flow {
            Layout.fillWidth: true
            layoutDirection: Qt.RightToLeft
            spacing: Theme.sp2
            PrimaryButton {
                tone: Theme.section("elaboracion")
                iconName: "save"
                text: dlg.closing ? qsTr("Guardar y seguir al cierre") : qsTr("Guardar")
                onClicked: dlg.saveAndContinue()
            }
            AppButton {
                tone: Theme.section("elaboracion")
                visible: dlg.closing
                text: qsTr("Seguir sin anotar")
                onClicked: { dlg.close(); dlg.proceed() }
            }
            AppButton {
                tone: Theme.section("elaboracion")
                text: qsTr("Cancelar (Esc)")
                onClicked: dlg.close()
            }
        }
    }
}
