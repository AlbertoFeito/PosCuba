import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

// Raciones de los productos de elaboracion: sumar lo preparado, mermas y movimientos de hoy.
Item {
    id: root

    readonly property var rows: marketCtrl.portions
    readonly property var activity: marketCtrl.activity
    property int selectedId: 0
    property string tab: "portions"     // "portions" (Raciones) | "supplies" (Insumos)
    readonly property bool portionsTab: tab === "portions"
    readonly property var current: {
        for (var i = 0; i < rows.length; ++i) {
            if (rows[i].id === selectedId)
                return rows[i]
        }
        return rows.length > 0 ? rows[0] : null
    }
    readonly property bool interactive: visible && !leftoversDialog.visible && !productDialog.visible
                                       && !supplyDialog.visible && !suppliesView.busy
    readonly property int colNum: Theme.compact ? 60 : 84
    readonly property int colCost: app.isAdmin ? (Theme.compact ? 62 : 90) : 0
    readonly property int headSize: Theme.compact ? Theme.fontSmall - 1 : Theme.fontSize

    function notify(message, isError) {
        var w = ApplicationWindow.window
        if (w && w.showToast)
            w.showToast(message, isError)
    }

    function currentIndex() {
        for (var i = 0; i < rows.length; ++i) {
            if (current && rows[i].id === current.id)
                return i
        }
        return -1
    }

    function move(step) {
        if (rows.length === 0)
            return
        var i = Math.max(0, Math.min(rows.length - 1, currentIndex() + step))
        selectedId = rows[i].id
        list.positionViewAtIndex(i, ListView.Contain)
    }

    function more(n) {
        var v = Number(qtyField.text.replace(",", "."))
        qtyField.text = String((isNaN(v) ? 0 : v) + n)
    }

    function add() {
        if (!current)
            return
        var name = current.name
        var qty = qtyField.text.trim()
        var r = marketCtrl.addPortions(current.id, qty, noteField.text)
        if (!r.ok) {
            notify(r.error, true)
            return
        }
        notify(qsTr("Sumadas %1 raciones de %2.").arg(fmt.qty(fmt.parseQty(qty))).arg(name), false)
        qtyField.text = ""
        noteField.text = ""
        list.forceActiveFocus()
    }

    onSelectedIdChanged: { qtyField.text = ""; noteField.text = "" }
    function showTab(name) {
        tab = name
        if (name === "supplies") {
            supplyCtrl.refresh()
            suppliesView.focusList()
        } else {
            list.forceActiveFocus()
        }
    }

    onVisibleChanged: if (visible) { marketCtrl.refresh(); supplyCtrl.refresh(); showTab(tab) }

    Shortcut {
        sequence: "Ctrl+N"
        enabled: root.interactive && app.isAdmin
        onActivated: root.portionsTab ? productDialog.openNew("prepared") : supplyDialog.openNew()
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.sp4
        spacing: Theme.sp3

        ScreenHeader {
            Layout.fillWidth: true
            section: "elaboracion"
            title: qsTr("Elaboración")
            subtitle: root.portionsTab ? qsTr("Raciones preparadas y mermas") : qsTr("Insumos para elaborar")
            HelpButton { topic: "elaboracion" }
            PrimaryButton {
                tone: Theme.section("elaboracion")
                iconName: "add"
                // Visible tambien sin sesion: si aparece con la pantalla oculta, Qt 6.4 no la acomoda.
                visible: app.isAdmin || !app.loggedIn
                text: root.portionsTab ? qsTr("Nuevo producto de elaboración") : qsTr("Nuevo insumo")
                focusPolicy: Qt.NoFocus
                onClicked: root.portionsTab ? productDialog.openNew("prepared") : supplyDialog.openNew()
                HelpTip { text: root.portionsTab ? qsTr("Crea un producto que se prepara aquí (Ctrl+N).")
                                                 : qsTr("Crea un insumo: pan, arroz, queso… con su propia existencia (Ctrl+N).") }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.sp2
            AppButton {
                Layout.preferredWidth: 220
                keepIcon: true
                iconName: "kitchen"
                text: qsTr("Raciones")
                tone: Theme.section("elaboracion")
                kind: root.portionsTab ? "primary" : "secondary"
                focusPolicy: Qt.NoFocus
                onClicked: root.showTab("portions")
                HelpTip { text: qsTr("Comida lista para vender: sumar raciones y anotar mermas.") }
            }
            AppButton {
                Layout.preferredWidth: 220
                keepIcon: true
                iconName: "container"
                text: supplyCtrl.lowCount > 0 ? qsTr("Insumos · %1 en poco").arg(supplyCtrl.lowCount) : qsTr("Insumos")
                tone: Theme.section("insumos")
                kind: root.portionsTab ? "secondary" : "primary"
                focusPolicy: Qt.NoFocus
                onClicked: root.showTab("supplies")
                HelpTip { text: qsTr("Lo que se usa para elaborar: lo que queda y lo que sale para la cocina.") }
            }
            Item { Layout.fillWidth: true }
        }

        SuppliesView {
            id: suppliesView
            visible: !root.portionsTab
            Layout.fillWidth: true
            Layout.fillHeight: true
        }

        RowLayout {
            visible: root.portionsTab
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: Theme.sp3

            // ---------- Tabla ----------
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 618
                color: Theme.surface
                border.color: Theme.border
                radius: Theme.radius
                clip: true

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 1
                    spacing: 0

                    TableHeader {
                        section: "elaboracion"
                        Layout.fillWidth: true
                        Row {
                            anchors.fill: parent
                            anchors.leftMargin: Theme.sp3
                            anchors.rightMargin: Theme.sp3
                            Label { width: list.nameWidth; height: parent.height; verticalAlignment: Text.AlignVCenter; text: qsTr("Producto"); font.bold: true; font.pixelSize: root.headSize; color: Theme.textMuted }
                            Label { width: root.colNum; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Quedan"); font.bold: true; font.pixelSize: root.headSize; color: Theme.textMuted; HelpTip { text: qsTr("Raciones listas para vender.") } }
                            Label { width: root.colNum; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Hechas"); font.bold: true; font.pixelSize: root.headSize; color: Theme.textMuted; HelpTip { text: qsTr("Raciones sumadas hoy.") } }
                            Label { width: root.colNum; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Vendidas"); font.bold: true; font.pixelSize: root.headSize; color: Theme.textMuted; HelpTip { text: qsTr("Vendidas hoy.") } }
                            Label { width: root.colNum; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Botadas"); font.bold: true; font.pixelSize: root.headSize; color: Theme.textMuted; HelpTip { text: qsTr("Merma anotada hoy.") } }
                            Label { visible: app.isAdmin; width: root.colCost; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Costo"); font.bold: true; font.pixelSize: root.headSize; color: Theme.textMuted; HelpTip { text: qsTr("Costo aproximado por ración.") } }
                        }
                    }

                    ListView {
                        id: list
                        readonly property int nameWidth: Math.max(100, width - 2 * Theme.sp3 - 4 * root.colNum - root.colCost)
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: root.rows
                        keyNavigationEnabled: false
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: ScrollBar { }
                        Keys.onUpPressed: root.move(-1)
                        Keys.onDownPressed: root.move(1)
                        Keys.onReturnPressed: qtyField.forceActiveFocus()
                        Keys.onEnterPressed: qtyField.forceActiveFocus()

                        delegate: Rectangle {
                            readonly property bool chosen: root.current !== null && root.current.id === modelData.id
                            width: list.width
                            height: 44
                            color: chosen ? Theme.selected("elaboracion") : index % 2 ? Theme.surfaceAlt : Theme.surface
                            Rectangle { width: 4; height: parent.height; visible: parent.chosen; color: Theme.section("elaboracion") }
                            Row {
                                anchors.fill: parent
                                anchors.leftMargin: Theme.sp3
                                anchors.rightMargin: Theme.sp3
                                Label { width: list.nameWidth; height: parent.height; verticalAlignment: Text.AlignVCenter; text: modelData.name; wrapMode: Text.Wrap; maximumLineCount: 2; elide: Text.ElideRight }
                                Label {
                                    width: root.colNum; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight
                                    text: modelData.portionsText
                                    font.bold: true
                                    font.pixelSize: Theme.fontMedium
                                    color: modelData.soldOut ? Theme.danger : modelData.low ? Theme.warning : Theme.text
                                }
                                Label { width: root.colNum; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: modelData.producedText }
                                Label { width: root.colNum; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: modelData.soldText }
                                Label { width: root.colNum; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: modelData.wastedText }
                                Label { visible: app.isAdmin; width: root.colCost; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: modelData.costText; color: Theme.textMuted }
                            }
                            MouseArea {
                                anchors.fill: parent
                                onClicked: { root.selectedId = modelData.id; list.forceActiveFocus() }
                            }
                        }

                        EmptyState {
                            parent: list
                            anchors.centerIn: parent
                            visible: list.count === 0
                            iconName: Theme.sectionIcon("elaboracion")
                            title: qsTr("No hay productos de elaboración.")
                            hint: app.isAdmin ? qsTr("Crea el primero con «Nuevo producto de elaboración».")
                                              : qsTr("Pide a un administrador que los cree.")
                        }
                    }
                }
            }

            // ---------- Panel del elegido ----------
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 382
                spacing: Theme.sp2

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: panel.implicitHeight + 2 * Theme.sp3
                    color: Theme.surface
                    border.color: Theme.border
                    radius: Theme.radius

                    ColumnLayout {
                        id: panel
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.margins: Theme.sp3
                        spacing: Theme.sp2

                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                Layout.fillWidth: true
                                text: root.current ? root.current.name : qsTr("Sin producto")
                                font.pixelSize: Theme.fontMedium
                                font.bold: true
                                wrapMode: Text.Wrap
                                maximumLineCount: 2
                                elide: Text.ElideRight
                            }
                            Label {
                                text: root.current ? root.current.portionsText : ""
                                font.pixelSize: Theme.fontTotal
                                font.bold: true
                                color: !root.current ? Theme.text : root.current.soldOut ? Theme.danger
                                       : root.current.low ? Theme.warning : Theme.section("elaboracion")
                            }
                            Label { text: qsTr("quedan"); color: Theme.textMuted }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Theme.sp2
                            Repeater {
                                model: 3
                                AppButton {
                                    readonly property int step: [5, 10, 20][index]
                                    Layout.fillWidth: true
                                    implicitHeight: 48
                                    tone: Theme.section("elaboracion")
                                    text: "+" + step
                                    font.pixelSize: Theme.fontMedium
                                    enabled: root.current !== null
                                    focusPolicy: Qt.NoFocus
                                    onClicked: root.more(step)
                                }
                            }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Theme.sp2
                            AppTextField {
                                id: qtyField
                                tone: Theme.section("elaboracion")
                                Layout.fillWidth: true
                                placeholderText: qsTr("Cantidad")
                                inputMethodHints: Qt.ImhFormattedNumbersOnly
                                enabled: root.current !== null
                                onAccepted: root.add()
                                Keys.onEscapePressed: list.forceActiveFocus()
                                HelpTip { text: qsTr("Raciones que se acaban de preparar. Los botones +5, +10 y +20 suman aquí.") }
                            }
                            PrimaryButton {
                                tone: Theme.section("elaboracion")
                                keepIcon: true
                                iconName: "add"
                                text: qsTr("Sumar raciones")
                                enabled: root.current !== null && qtyField.text.trim() !== ""
                                focusPolicy: Qt.NoFocus
                                onClicked: root.add()
                            }
                        }
                        AppTextField {
                            id: noteField
                            tone: Theme.section("elaboracion")
                            Layout.fillWidth: true
                            maximumLength: 120
                            placeholderText: qsTr("Nota (opcional)")
                            enabled: root.current !== null
                            onAccepted: root.add()
                        }
                        AppButton {
                            Layout.fillWidth: true
                            kind: "dangerOutline"
                            iconName: "trash"
                            text: qsTr("Registrar merma")
                            enabled: marketCtrl.hasLeftovers
                            focusPolicy: Qt.NoFocus
                            onClicked: leftoversDialog.openNew()
                            HelpTip { text: qsTr("Anota lo que se botó. Lo demás queda para mañana.") }
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    color: Theme.surface
                    border.color: Theme.border
                    radius: Theme.radius
                    clip: true

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 1
                        spacing: 0
                        TableHeader {
                            section: "elaboracion"
                            Layout.fillWidth: true
                            implicitHeight: 30
                            height: 30
                            Label {
                                anchors.fill: parent
                                anchors.leftMargin: Theme.sp3
                                verticalAlignment: Text.AlignVCenter
                                text: qsTr("Movimientos de hoy")
                                font.bold: true
                            }
                        }
                        ListView {
                            id: history
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            model: root.activity
                            boundsBehavior: Flickable.StopAtBounds
                            ScrollBar.vertical: ScrollBar { }

                            delegate: Rectangle {
                                width: history.width
                                height: 44
                                color: index % 2 ? Theme.surfaceAlt : Theme.surface
                                Column {
                                    anchors.fill: parent
                                    anchors.leftMargin: Theme.sp3
                                    anchors.rightMargin: Theme.sp3
                                    anchors.topMargin: 3
                                    Label {
                                        width: parent.width
                                        text: modelData.kindText + " " + modelData.qtyText + " · " + modelData.productName
                                        color: modelData.kind === "waste" ? Theme.danger : Theme.text
                                        elide: Text.ElideRight
                                    }
                                    Label {
                                        width: parent.width
                                        text: modelData.timeText + " · " + modelData.userName
                                              + (modelData.note !== "" ? " · " + modelData.note : "")
                                        color: Theme.textMuted
                                        font.pixelSize: Theme.fontSmall
                                        elide: Text.ElideRight
                                    }
                                }
                            }

                            Label {
                                parent: history
                                anchors.centerIn: parent
                                visible: history.count === 0
                                text: qsTr("Sin movimientos hoy.")
                                color: Theme.textMuted
                            }
                        }
                    }
                }
            }
        }
    }

    SupplyDialog {
        id: supplyDialog
        onSaved: {
            root.notify(qsTr("Insumo guardado."), false)
            suppliesView.selectedId = supplyDialog.savedId
        }
        onClosed: suppliesView.focusList()
    }

    LeftoversDialog {
        id: leftoversDialog
        onClosed: list.forceActiveFocus()
    }

    ProductDialog {
        id: productDialog
        onSaved: {
            root.notify(qsTr("Producto guardado."), false)
            root.selectedId = productDialog.savedId
        }
        onClosed: list.forceActiveFocus()
    }
}
