import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

// Pasar un producto del mercado a un insumo de elaboracion. Sin costos: lo usa tambien el cajero.
AppDialog {
    section: "insumos"
    id: dlg
    scanSafe: true

    property var product: ({})       // saleProduct(); vacio = todavia hay que elegirlo
    property var choices: []
    property var results: []
    property bool picking: false     // abierto con "Traer del Mercado"
    property bool inEdited: false
    property string errorText: ""
    property string helpTopic: "inventario"
    property string lastSummary: ""   // frase del ultimo traslado hecho
    signal done()

    readonly property bool hasProduct: product.id !== undefined
    readonly property bool creating: app.isAdmin && targetCombo.currentIndex === choices.length
    readonly property var target: targetCombo.currentIndex >= 0 && targetCombo.currentIndex < choices.length
                                  ? choices[targetCombo.currentIndex] : null
    readonly property string targetName: creating ? newName.text.trim() : target ? target.name : ""
    readonly property string targetUnit: creating ? newUnit.currentText : target ? target.unit : ""
    readonly property string inText: inEdited ? qtyIn.text.trim() : qtyOut.text.trim()
    readonly property bool ready: hasProduct && targetName !== "" && qtyOut.text.trim() !== "" && inText !== ""

    // La cantidad como la muestra el resto del programa ("1,50" -> "1.5").
    function normal(text) {
        var milli = fmt.parseQty(text)
        return milli >= 0 ? fmt.qty(milli) : text.trim()
    }

    function reset() {
        product = ({})
        choices = []
        results = []
        errorText = ""
        searchField.text = ""
        qtyOut.text = ""
        qtyIn.text = ""
        noteField.text = ""
        inEdited = false
    }

    // Desde Inventario, con el producto ya elegido.
    function openFor(productId) {
        reset()
        picking = false
        helpTopic = "inventario"
        choose(productId)
        open()
    }

    // Desde Elaboracion: primero se busca el producto.
    function openPick() {
        reset()
        picking = true
        helpTopic = "elaboracion"
        results = supplyCtrl.searchSaleProducts("")
        open()
    }

    function choose(productId) {
        var p = supplyCtrl.saleProduct(productId)
        if (p.id === undefined)
            return
        var list = supplyCtrl.supplyChoices(p.id)
        var names = []
        var index = -1
        for (var i = 0; i < list.length; ++i) {
            names.push(list[i].name + " (" + list[i].stockText + " " + list[i].unit + ")")
            // El recordado viene primero; si no, el del mismo nombre.
            if (index < 0 && (list[i].remembered || list[i].name.toLowerCase() === p.name.toLowerCase()))
                index = i
        }
        if (app.isAdmin)
            names.push(qsTr("Crear insumo nuevo…"))
        choices = list
        targetCombo.model = names
        targetCombo.currentIndex = index >= 0 ? index : app.isAdmin ? list.length : -1   // el cajero elige
        newName.text = p.name
        newUnit.currentIndex = Math.max(0, productCtrl.units.indexOf(p.unit))
        newMin.text = ""
        product = p
        errorText = ""
        Qt.callLater(qtyOut.forceActiveFocus)
    }

    function save() {
        if (!ready)
            return
        var summary = sentence.text
        var r = supplyCtrl.moveToSupply(product.id,
                                        creating ? { "name": newName.text, "unit": newUnit.currentText, "minQty": newMin.text }
                                                 : target.id,
                                        qtyOut.text, inText, noteField.text)
        if (!r.ok) {
            errorText = r.error
            return
        }
        close()
        lastSummary = summary
        done()
    }

    onAboutToShow: help.enter(helpTopic)
    onAboutToHide: help.leave(helpTopic)
    title: picking ? qsTr("Traer del Mercado") : qsTr("Pasar a elaboración")
    modal: true
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(620, parent.width - 40)
    closePolicy: Popup.CloseOnEscape
    onOpened: hasProduct ? qtyOut.forceActiveFocus() : searchField.forceActiveFocus()

    Shortcut { sequence: "Ctrl+S"; enabled: dlg.visible; onActivated: dlg.save() }

    ColumnLayout {
        anchors.fill: parent
        spacing: Theme.sp2

        // ---- Elegir el producto ----
        AppTextField {
            id: searchField
            scanSafe: false
            tone: dlg.tone
            visible: dlg.picking && !dlg.hasProduct
            Layout.fillWidth: true
            placeholderText: qsTr("Buscar en el mercado: nombre, código o escanear")
            onTextEdited: dlg.results = supplyCtrl.searchSaleProducts(text)
            onAccepted: {
                if (dlg.results.length > 0)
                    dlg.choose(dlg.results[0].id)
                else
                    selectAll()   // rechazado: el siguiente escaneo lo reemplaza
            }
            Keys.onDownPressed: pickList.forceActiveFocus()
        }
        Rectangle {
            visible: dlg.picking && !dlg.hasProduct
            Layout.fillWidth: true
            Layout.preferredHeight: 240
            color: Theme.surfaceAlt
            border.color: Theme.border
            radius: Theme.radius
            clip: true
            ListView {
                id: pickList
                property bool scanSafe: false   // lo escaneado va al buscador
                anchors.fill: parent
                anchors.margins: 1
                clip: true
                model: dlg.results
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar { }
                Keys.forwardTo: [pickCatcher]
                ScanCatcher {
                    id: pickCatcher
                    target: searchField
                    onTyped: dlg.results = supplyCtrl.searchSaleProducts(searchField.text)
                }
                Keys.onReturnPressed: if (currentIndex >= 0) dlg.choose(dlg.results[currentIndex].id)
                Keys.onEnterPressed: if (currentIndex >= 0) dlg.choose(dlg.results[currentIndex].id)
                delegate: Rectangle {
                    width: pickList.width
                    height: 38
                    color: ListView.isCurrentItem && pickList.activeFocus ? Theme.selected("insumos") : "transparent"
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: Theme.sp3
                        anchors.rightMargin: Theme.sp3
                        Label { text: modelData.name; Layout.fillWidth: true; elide: Text.ElideRight }
                        Label { text: qsTr("hay %1 %2").arg(modelData.stockText).arg(modelData.unit); color: Theme.textMuted }
                    }
                    MouseArea { anchors.fill: parent; onClicked: dlg.choose(modelData.id) }
                }
                Label {
                    anchors.centerIn: parent
                    visible: pickList.count === 0
                    text: qsTr("No hay productos del mercado con existencia.")
                    color: Theme.textMuted
                }
            }
        }

        // ---- Cantidades ----
        GridLayout {
            visible: dlg.hasProduct
            Layout.fillWidth: true
            columns: 2
            columnSpacing: Theme.sp3
            rowSpacing: Theme.sp2

            Label { text: qsTr("Del mercado") }
            RowLayout {
                Layout.fillWidth: true
                Label {
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                    font.bold: true
                    text: dlg.hasProduct ? qsTr("%1 · hay %2 %3").arg(dlg.product.name).arg(dlg.product.stockText).arg(dlg.product.unit) : ""
                }
                AppButton {
                    visible: dlg.picking
                    tone: dlg.tone
                    text: qsTr("Cambiar")
                    onClicked: { dlg.product = ({}); searchField.forceActiveFocus() }
                }
            }
            Label { text: qsTr("Cantidad que sale") }
            RowLayout {
                spacing: Theme.sp2
                AppTextField {
                    id: qtyOut
                    tone: dlg.tone
                    Layout.preferredWidth: 140
                    inputMethodHints: Qt.ImhFormattedNumbersOnly
                    onTextChanged: { dlg.errorText = ""; if (!dlg.inEdited) qtyIn.text = text }
                    onAccepted: dlg.save()
                }
                Label { text: dlg.product.unit || ""; color: Theme.textMuted }
            }
            Label { text: qsTr("Al insumo") }
            AppComboBox {
                id: targetCombo
                tone: dlg.tone
                displayText: currentIndex < 0 ? qsTr("Elige el insumo…") : currentText
                Layout.fillWidth: true
                HelpTip { text: qsTr("Se recuerda para la próxima vez.") }
            }
            Label { visible: dlg.creating; text: qsTr("Nombre del insumo") }
            AppTextField {
                id: newName
                visible: dlg.creating
                tone: dlg.tone
                Layout.fillWidth: true
                maximumLength: 120
            }
            Label { visible: dlg.creating; text: qsTr("Unidad y aviso") }
            RowLayout {
                visible: dlg.creating
                spacing: Theme.sp2
                AppComboBox { id: newUnit; tone: dlg.tone; Layout.preferredWidth: 100; model: productCtrl.units }
                AppTextField {
                    id: newMin
                    tone: dlg.tone
                    Layout.preferredWidth: 230
                    placeholderText: qsTr("Avisar cuando queden")
                    inputMethodHints: Qt.ImhFormattedNumbersOnly
                }
            }
            Label { text: qsTr("Cantidad que entra") }
            RowLayout {
                spacing: Theme.sp2
                AppTextField {
                    id: qtyIn
                    tone: dlg.tone
                    Layout.preferredWidth: 140
                    inputMethodHints: Qt.ImhFormattedNumbersOnly
                    onTextEdited: { dlg.inEdited = text !== qtyOut.text; dlg.errorText = "" }
                    onAccepted: dlg.save()
                    HelpTip { text: qsTr("En la unidad del insumo. Por ejemplo, sale 1 paquete y entran 5 lb.") }
                }
                Label { text: dlg.targetUnit; color: Theme.textMuted }
            }
            Label { text: qsTr("Nota") }
            AppTextField {
                id: noteField
                tone: dlg.tone
                Layout.fillWidth: true
                maximumLength: 120
                placeholderText: qsTr("Opcional")
                onAccepted: dlg.save()
            }
        }

        // El sitio de la frase esta reservado: la ventana no se mueve al escribir.
        Label {
            id: sentence
            Layout.fillWidth: true
            Layout.preferredHeight: Math.ceil(2 * sentenceMetrics.height) + 2
            visible: dlg.hasProduct
            wrapMode: Text.Wrap
            fontSizeMode: Text.Fit
            minimumPixelSize: 10
            font.bold: true
            color: dlg.tone
            text: dlg.ready ? qsTr("Salen %1 %2 de «%3» del mercado y entran %4 %5 en el insumo «%6».")
                                  .arg(dlg.normal(qtyOut.text)).arg(dlg.product.unit).arg(dlg.product.name)
                                  .arg(dlg.normal(dlg.inText)).arg(dlg.targetUnit).arg(dlg.targetName) : ""
            FontMetrics { id: sentenceMetrics; font: sentence.font }
        }
        Label {
            Layout.fillWidth: true
            visible: dlg.hasProduct && !app.isAdmin && dlg.choices.length === 0
            wrapMode: Text.Wrap
            color: Theme.warning
            text: qsTr("Todavía no hay insumos. Pide a un administrador que cree el primero.")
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
            PrimaryButton {
                tone: dlg.tone
                iconName: "check"
                text: qsTr("Pasar a elaboración")
                enabled: dlg.ready
                onClicked: dlg.save()
            }
        }
    }
}
