import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

// Traslado de un producto cerrado a la otra area, 1 a 1. Muestra cuanto hay a cada lado y
// como quedaria. Sin costos: lo usa tambien el cajero.
AppDialog {
    id: dlg
    scanSafe: true

    property string fromArea: "market"
    property var product: ({})       // twinOf(); vacio = todavia hay que elegirlo
    property var results: []
    property bool picking: false
    property string errorText: ""
    property string helpTopic: "inventario"
    property string lastSummary: ""
    signal done()

    readonly property bool hasProduct: product.id !== undefined
    readonly property string toArea: fromArea === "market" ? "cafe" : "market"
    readonly property bool creating: hasProduct && !product.exists
    readonly property real qtyMilli: fmt.parseQty(qtyField.text)
    readonly property real fromMilli: hasProduct ? fmt.parseQty(product.stockText) : 0
    readonly property real toMilli: hasProduct && product.exists ? fmt.parseQty(product.twinStockText) : 0
    readonly property bool tooMuch: qtyMilli > fromMilli
    readonly property bool ready: hasProduct && product.canTransfer === true && qtyMilli > 0 && !tooMuch
                                  && (!creating || priceField.text.trim() !== "")

    function reset(from) {
        fromArea = from
        product = ({})
        results = []
        errorText = ""
        searchField.text = ""
        qtyField.text = ""
        noteField.text = ""
        nameField.text = ""
        priceField.text = ""
        minField.text = ""
    }

    // Desde Inventario, con el producto ya elegido.
    function openFor(productId, from) {
        reset(from)
        picking = false
        helpTopic = "inventario"
        choose(productId)
        open()
    }

    // Desde Venta: primero se busca el producto.
    function openPick(from) {
        reset(from)
        picking = true
        helpTopic = "venta"
        results = supplyCtrl.transferChoices(from, "")
        open()
    }

    function choose(productId) {
        var p = supplyCtrl.twinOf(productId)
        if (p.id === undefined)
            return
        product = p
        nameField.text = p.name
        errorText = ""
        Qt.callLater(qtyField.forceActiveFocus)
    }

    function save() {
        if (!ready)
            return
        var summary = qsTr("Pasaron %1 %2 de %3 a %4.").arg(fmt.qty(qtyMilli)).arg(product.unit)
                      .arg(product.name).arg(Theme.areaName(toArea))
        var create = creating ? { "name": nameField.text, "price": priceField.text, "minQty": minField.text } : {}
        var r = supplyCtrl.transfer(product.id, qtyField.text, noteField.text, create)
        if (!r.ok) {
            errorText = r.error
            return
        }
        close()
        lastSummary = summary
        done()
    }

    section: "inventario"
    iconName: toArea === "cafe" ? "kitchen" : "sale"
    onAboutToShow: help.enter(helpTopic)
    onAboutToHide: help.leave(helpTopic)
    title: toArea === "cafe" ? (picking ? qsTr("Traer del Mercado") : qsTr("Pasar a Cafetería"))
                             : qsTr("Pasar a Mercado")
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(620, parent.width - 40)
    closePolicy: Popup.CloseOnEscape
    onOpened: hasProduct ? qtyField.forceActiveFocus() : searchField.forceActiveFocus()

    Shortcut { sequence: "Ctrl+S"; enabled: dlg.visible; onActivated: dlg.save() }

    ColumnLayout {
        anchors.fill: parent
        spacing: Theme.sp2

        // ---- Elegir el producto ----
        AppTextField {
            id: searchField
            scanSafe: false
            tone: Theme.areaColor(dlg.fromArea)
            visible: dlg.picking && !dlg.hasProduct
            Layout.fillWidth: true
            placeholderText: qsTr("Buscar en %1: nombre, código o escanear").arg(Theme.areaName(dlg.fromArea))
            onTextEdited: dlg.results = supplyCtrl.transferChoices(dlg.fromArea, text)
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
            Layout.preferredHeight: 260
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
                    onTyped: dlg.results = supplyCtrl.transferChoices(dlg.fromArea, searchField.text)
                }
                Keys.onReturnPressed: if (currentIndex >= 0) dlg.choose(dlg.results[currentIndex].id)
                Keys.onEnterPressed: if (currentIndex >= 0) dlg.choose(dlg.results[currentIndex].id)
                delegate: Rectangle {
                    width: pickList.width
                    height: 38
                    color: ListView.isCurrentItem && pickList.activeFocus ? Theme.tint(Theme.areaColor(dlg.fromArea), 0.3) : "transparent"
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
                    text: qsTr("No hay productos con existencia en %1.").arg(Theme.areaName(dlg.fromArea))
                    color: Theme.textMuted
                }
            }
        }

        // ---- Los dos lados ----
        RowLayout {
            visible: dlg.hasProduct
            Layout.fillWidth: true
            Label {
                Layout.fillWidth: true
                text: dlg.hasProduct ? dlg.product.name : ""
                font.pixelSize: Theme.fontMedium
                font.bold: true
                elide: Text.ElideRight
            }
            AppButton {
                visible: dlg.picking
                text: qsTr("Cambiar")
                onClicked: { dlg.product = ({}); searchField.forceActiveFocus() }
            }
        }
        RowLayout {
            visible: dlg.hasProduct
            Layout.fillWidth: true
            spacing: Theme.sp2
            Repeater {
                model: 2
                Rectangle {
                    readonly property bool from: index === 0
                    readonly property string area: from ? dlg.fromArea : dlg.toArea
                    readonly property real now: from ? dlg.fromMilli : dlg.toMilli
                    readonly property real moved: dlg.qtyMilli > 0 && !dlg.tooMuch ? dlg.qtyMilli : 0
                    Layout.fillWidth: true
                    Layout.preferredWidth: 100
                    Layout.preferredHeight: 92
                    radius: Theme.radius
                    color: Theme.tint(Theme.areaColor(area), Theme.dark ? 0.16 : 0.12)
                    border.color: Theme.areaColor(area)
                    Column {
                        anchors.centerIn: parent
                        spacing: 2
                        Label {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: Theme.areaName(area)
                            font.bold: true
                        }
                        Label {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: dlg.hasProduct ? qsTr("hay %1 %2").arg(fmt.qty(now)).arg(dlg.product.unit) : ""
                            color: Theme.textMuted
                        }
                        Label {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: dlg.hasProduct ? qsTr("quedarían %1 %2").arg(fmt.qty(from ? now - moved : now + moved)).arg(dlg.product.unit) : ""
                            font.bold: true
                            font.pixelSize: Theme.fontMedium
                        }
                    }
                }
            }
        }
        RowLayout {
            visible: dlg.hasProduct
            spacing: Theme.sp3
            Label { text: qsTr("Cantidad que pasa") }
            AppTextField {
                id: qtyField
                tone: Theme.areaColor(dlg.toArea)
                Layout.preferredWidth: 140
                inputMethodHints: Qt.ImhFormattedNumbersOnly
                onTextChanged: dlg.errorText = ""
                onAccepted: dlg.save()
            }
            Label { text: dlg.hasProduct ? dlg.product.unit : ""; color: Theme.textMuted }
        }

        // ---- Todavia no existe al otro lado ----
        Label {
            visible: dlg.creating
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            color: Theme.warning
            text: app.isAdmin
                  ? qsTr("Todavía no existe en %1: se crea ahora, con el mismo código de barras.").arg(Theme.areaName(dlg.toArea))
                  : qsTr("Todavía no existe en %1. Pide a un administrador que lo cree.").arg(Theme.areaName(dlg.toArea))
        }
        GridLayout {
            visible: dlg.creating && app.isAdmin
            Layout.fillWidth: true
            columns: 2
            columnSpacing: Theme.sp3
            rowSpacing: Theme.sp2
            Label { text: qsTr("Nombre") }
            AppTextField { id: nameField; Layout.fillWidth: true; maximumLength: 120; onAccepted: dlg.save() }
            Label { text: qsTr("Precio de venta *") }
            AppTextField {
                id: priceField
                Layout.preferredWidth: 140
                placeholderText: "0.00"
                inputMethodHints: Qt.ImhFormattedNumbersOnly
                onTextChanged: dlg.errorText = ""
                onAccepted: dlg.save()
            }
            Label { text: qsTr("Avisar cuando queden") }
            AppTextField {
                id: minField
                Layout.preferredWidth: 140
                placeholderText: qsTr("Sin alerta")
                inputMethodHints: Qt.ImhFormattedNumbersOnly
                onAccepted: dlg.save()
            }
        }

        RowLayout {
            visible: dlg.hasProduct
            Layout.fillWidth: true
            spacing: Theme.sp3
            Label { text: qsTr("Nota") }
            AppTextField {
                id: noteField
                Layout.fillWidth: true
                maximumLength: 120
                placeholderText: qsTr("Opcional")
                onAccepted: dlg.save()
            }
        }
        // Sitio reservado: la ventana no se mueve al escribir.
        Label {
            Layout.fillWidth: true
            Layout.preferredHeight: 2 * Theme.fontSize + 8
            visible: dlg.hasProduct
            wrapMode: Text.Wrap
            color: Theme.danger
            text: dlg.errorText !== "" ? dlg.errorText
                  : dlg.hasProduct && dlg.tooMuch ? qsTr("Solo hay %1 %2.").arg(dlg.product.stockText).arg(dlg.product.unit) : ""
        }
        RowLayout {
            Layout.alignment: Qt.AlignRight
            spacing: Theme.sp2
            AppButton { text: qsTr("Cancelar (Esc)"); onClicked: dlg.close() }
            PrimaryButton {
                tone: Theme.areaColor(dlg.toArea)
                iconName: "check"
                text: dlg.toArea === "cafe" ? qsTr("Pasar a Cafetería") : qsTr("Pasar a Mercado")
                enabled: dlg.ready
                onClicked: dlg.save()
            }
        }
    }
}
