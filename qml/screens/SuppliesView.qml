import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

// Pantalla de Insumos: lo que queda, lo que sale para la cocina y lo que vuelve.
RowLayout {
    id: root
    spacing: Theme.sp3

    readonly property var rows: supplyCtrl.supplies
    readonly property var activity: supplyCtrl.activity
    property int selectedId: 0
    readonly property var current: {
        for (var i = 0; i < rows.length; ++i) {
            if (rows[i].id === selectedId)
                return rows[i]
        }
        return rows.length > 0 ? rows[0] : null
    }
    readonly property bool busy: moveDialog.visible
    signal editRequested(int supplyId)
    signal deactivateRequested(int supplyId, string name)
    signal inactiveRequested()
    readonly property int colNum: Theme.compact ? 70 : 100
    readonly property int colState: Theme.compact ? 64 : 90
    readonly property int colCost: app.isAdmin ? (Theme.compact ? 62 : 90) : 0
    readonly property int headSize: Theme.compact ? Theme.fontSmall - 1 : Theme.fontSize

    // Lectura con el foco en un campo protegido: no se escribe nada y se avisa.
    function scanRead(code) {
        notify(qsTr("Se leyó el código %1. Guarda o cancela antes de escanear otro.").arg(code), true)
    }

    function notify(message, isError) {
        var w = ApplicationWindow.window
        if (w && w.showToast)
            w.showToast(message, isError)
    }

    function focusList() { list.forceActiveFocus() }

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

    function apply(back) {
        if (!current || qtyField.text.trim() === "")
            return
        var name = current.name
        var unit = current.unit
        var typed = qtyField.text.trim()
        var r = back ? supplyCtrl.giveBack(current.id, typed, noteField.text)
                     : supplyCtrl.takeOut(current.id, typed, noteField.text)
        if (!r.ok) {
            notify(r.error, true)
            return
        }
        var qty = fmt.qty(fmt.parseQty(typed))
        notify(back ? qsTr("Devueltos %1 %2 de %3.").arg(qty).arg(unit).arg(name)
                    : qsTr("Salieron %1 %2 de %3 para la cocina.").arg(qty).arg(unit).arg(name), false)
        qtyField.text = ""
        noteField.text = ""
        list.forceActiveFocus()
    }

    onSelectedIdChanged: { qtyField.text = ""; noteField.text = "" }

    // ---------- Tabla ----------
    ColumnLayout {
    Layout.fillWidth: true
    Layout.fillHeight: true
    Layout.preferredWidth: 618
    spacing: Theme.sp2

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
                section: "insumos"
                Layout.fillWidth: true
                Row {
                    anchors.fill: parent
                    anchors.leftMargin: Theme.sp3
                    anchors.rightMargin: Theme.sp3
                    Label { width: list.nameWidth; height: parent.height; verticalAlignment: Text.AlignVCenter; text: qsTr("Insumo"); font.bold: true; font.pixelSize: root.headSize; color: Theme.textMuted }
                    Label { width: root.colNum; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Queda"); font.bold: true; font.pixelSize: root.headSize; color: Theme.textMuted }
                    Label { width: root.colNum; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Sacado hoy"); font.bold: true; font.pixelSize: root.headSize; color: Theme.textMuted; HelpTip { text: qsTr("Lo que salió hoy para la cocina, menos lo devuelto.") } }
                    Label { width: root.colState; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Aviso"); font.bold: true; font.pixelSize: root.headSize; color: Theme.textMuted }
                    Label { visible: app.isAdmin; width: root.colCost; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Costo"); font.bold: true; font.pixelSize: root.headSize; color: Theme.textMuted; HelpTip { text: qsTr("Costo de cada unidad del insumo.") } }
                }
            }

            ListView {
                id: list
                readonly property int nameWidth: Math.max(90, width - 2 * Theme.sp3 - 2 * root.colNum - root.colState - root.colCost)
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
                    color: chosen ? Theme.selected("insumos") : index % 2 ? Theme.surfaceAlt : Theme.surface
                    Rectangle { width: 4; height: parent.height; visible: parent.chosen; color: Theme.section("insumos") }
                    Row {
                        anchors.fill: parent
                        anchors.leftMargin: Theme.sp3
                        anchors.rightMargin: Theme.sp3
                        Label { width: list.nameWidth; height: parent.height; verticalAlignment: Text.AlignVCenter; text: modelData.name; wrapMode: Text.Wrap; maximumLineCount: 2; elide: Text.ElideRight }
                        Label {
                            width: root.colNum; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight
                            text: modelData.stockText + " " + modelData.unit
                            font.bold: true
                            color: modelData.empty ? Theme.danger : modelData.low ? Theme.warning : Theme.text
                        }
                        Label { width: root.colNum; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: modelData.usedTodayText }
                        Label {
                            width: root.colState; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight
                            text: modelData.empty ? qsTr("No hay") : modelData.low ? qsTr("Poco") : ""
                            font.bold: true
                            color: modelData.empty ? Theme.danger : Theme.warning
                        }
                        Label { visible: app.isAdmin; width: root.colCost; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: modelData.costText; color: Theme.textMuted }
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: { root.selectedId = modelData.id; list.forceActiveFocus() }
                        onDoubleClicked: if (app.isAdmin) root.editRequested(modelData.id)
                    }
                }

                EmptyState {
                    parent: list
                    anchors.centerIn: parent
                    visible: list.count === 0
                    iconName: Theme.sectionIcon("insumos")
                    title: qsTr("No hay insumos.")
                    hint: app.isAdmin ? qsTr("Crea el primero con «Nuevo insumo», cómpralo en Compras o tráelo del mercado.")
                                      : qsTr("Pide a un administrador que los cree.")
                }
            }
        }
    }

    // El administrador edita y desactiva insumos aqui mismo.
    RowLayout {
        visible: app.isAdmin || !app.loggedIn
        Layout.fillWidth: true
        spacing: Theme.sp2
        AppButton {
            tone: Theme.section("insumos")
            iconName: "edit"
            text: qsTr("Editar (F3)")
            enabled: root.current !== null
            focusPolicy: Qt.NoFocus
            onClicked: root.editRequested(root.current.id)
        }
        AppButton {
            kind: "dangerOutline"
            text: qsTr("Desactivar")
            enabled: root.current !== null
            focusPolicy: Qt.NoFocus
            onClicked: root.deactivateRequested(root.current.id, root.current.name)
        }
        Item { Layout.fillWidth: true }
        AppButton {
            tone: Theme.section("insumos")
            text: qsTr("Desactivados…")
            focusPolicy: Qt.NoFocus
            onClicked: root.inactiveRequested()
            HelpTip { text: qsTr("Insumos desactivados, para reactivarlos.") }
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
                        text: root.current ? root.current.name : qsTr("Sin insumo")
                        font.pixelSize: Theme.fontMedium
                        font.bold: true
                        wrapMode: Text.Wrap
                        maximumLineCount: 2
                        elide: Text.ElideRight
                    }
                    Label {
                        text: root.current ? root.current.stockText : ""
                        font.pixelSize: Theme.compact ? Theme.fontLarge : Theme.fontTotal
                        font.bold: true
                        color: !root.current ? Theme.text : root.current.empty ? Theme.danger
                               : root.current.low ? Theme.warning : Theme.section("insumos")
                    }
                    Label { text: root.current ? root.current.unit : ""; color: Theme.textMuted }
                }
                Label { text: qsTr("Sale para la cocina"); font.bold: true; color: Theme.section("insumos") }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.sp2
                    AppTextField {
                        id: qtyField
                        scanSafe: true
                        tone: Theme.section("insumos")
                        Layout.fillWidth: true
                        Layout.minimumWidth: 70
                        placeholderText: Theme.compact ? "0" : qsTr("Cantidad")
                        inputMethodHints: Qt.ImhFormattedNumbersOnly
                        enabled: root.current !== null
                        onAccepted: root.apply(false)
                        Keys.onEscapePressed: list.forceActiveFocus()
                    }
                    Repeater {
                        model: 3
                        AppButton {
                            readonly property int step: [1, 5, 10][index]
                            Layout.preferredWidth: Theme.compact ? 44 : 56
                            leftPadding: 0
                            rightPadding: 0
                            tone: Theme.section("insumos")
                            text: "+" + step
                            enabled: root.current !== null
                            focusPolicy: Qt.NoFocus
                            onClicked: root.more(step)
                        }
                    }
                }
                AppTextField {
                    id: noteField
                    scanSafe: true
                    tone: Theme.section("insumos")
                    Layout.fillWidth: true
                    maximumLength: 120
                    placeholderText: qsTr("Nota (opcional)")
                    enabled: root.current !== null
                    onAccepted: root.apply(false)
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.sp2
                    PrimaryButton {
                        tone: Theme.section("insumos")
                        Layout.fillWidth: true
                        keepIcon: true
                        iconName: "kitchen"
                        text: qsTr("Sacar")
                        enabled: root.current !== null && qtyField.text.trim() !== ""
                        focusPolicy: Qt.NoFocus
                        onClicked: root.apply(false)
                        HelpTip { text: qsTr("Anota que salió para la cocina. Queda tu nombre y la hora.") }
                    }
                    AppButton {
                        tone: Theme.section("insumos")
                        Layout.fillWidth: true
                        text: qsTr("Devolver")
                        enabled: root.current !== null && qtyField.text.trim() !== ""
                        focusPolicy: Qt.NoFocus
                        onClicked: root.apply(true)
                        HelpTip { text: qsTr("Lo que sobró y vuelve al almacén. No puede pasar de lo sacado hoy.") }
                    }
                }
                AppButton {
                    // Visible tambien sin sesion: si aparece con la pantalla oculta, Qt 6.4 no la acomoda.
                    visible: supplyCtrl.canTransfer || !app.loggedIn
                    Layout.fillWidth: true
                    tone: Theme.areaColor("market")
                    keepIcon: true
                    iconName: "sale"
                    text: qsTr("Traer del Mercado")
                    focusPolicy: Qt.NoFocus
                    onClicked: moveDialog.openPick()
                    HelpTip { text: qsTr("Pasa un producto de venta a un insumo: baja del mercado y sube aquí.") }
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
                    section: "insumos"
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
                                text: modelData.kindText + " " + modelData.qtyText + " · " + modelData.supplyName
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

    MoveToSupplyDialog {
        id: moveDialog
        onDone: root.notify(lastSummary, false)
        onClosed: list.forceActiveFocus()
    }
}
