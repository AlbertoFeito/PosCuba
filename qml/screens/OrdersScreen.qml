import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

// Pedidos cobrados: pendientes en tarjetas y entregados hoy.
Item {
    id: root

    readonly property var pending: marketCtrl.pendingOrders
    readonly property var delivered: marketCtrl.deliveredOrders
    property int selected: 0
    // El pedido con mas renglones fija el alto de todas las tarjetas.
    readonly property int maxLines: {
        var chars = Math.max(10, Math.floor((grid.cellWidth - 40) / 9))
        var most = 1
        for (var i = 0; i < pending.length; ++i) {
            var lines = pending[i].itemsText.split("\n")
            var n = 0
            for (var j = 0; j < lines.length; ++j)
                n += Math.ceil(lines[j].length / chars)
            most = Math.max(most, n)
        }
        return Math.min(most, 12)
    }
    readonly property bool anyNote: {
        for (var i = 0; i < pending.length; ++i) {
            if (pending[i].note !== "")
                return true
        }
        return false
    }

    function notify(message, isError) {
        var w = ApplicationWindow.window
        if (w && w.showToast)
            w.showToast(message, isError)
    }

    function reload() {
        var y = grid.contentY
        marketCtrl.refresh()
        grid.contentY = Math.max(grid.originY, Math.min(y, grid.originY + Math.max(0, grid.contentHeight - grid.height)))
    }

    function serviceTone(service) {
        return service === "takeaway" ? Theme.section("compras") : Theme.section("inventario")
    }

    function deliver(order) {
        var r = marketCtrl.deliver(order.id)
        notify(r.ok ? qsTr("Pedido %1 entregado.").arg(order.number) : r.error, !r.ok)
        grid.forceActiveFocus()
    }

    function undeliver(order) {
        var r = marketCtrl.undeliver(order.id)
        notify(r.ok ? qsTr("Pedido %1 vuelve a pendientes.").arg(order.number) : r.error, !r.ok)
        grid.forceActiveFocus()
    }

    function kitchenTicket(order) {
        var r = ticketCtrl.emitKitchen(order.id)
        if (!r.ok)
            notify(r.error, true)
        else if (ticketCtrl.usesPdf)
            notify(qsTr("Comanda del pedido %1 guardada en %2").arg(order.number).arg(r.path), false)
        else
            notify(qsTr("Comanda del pedido %1 enviada a la impresora.").arg(order.number), false)
        grid.forceActiveFocus()
    }

    function move(step) {
        if (pending.length === 0)
            return
        selected = Math.max(0, Math.min(pending.length - 1, selected + step))
        grid.positionViewAtIndex(selected, GridView.Contain)
    }

    function deliverSelected() {
        if (selected >= 0 && selected < pending.length)
            deliver(pending[selected])
    }

    onPendingChanged: selected = Math.max(0, Math.min(selected, pending.length - 1))
    onVisibleChanged: if (visible) { marketCtrl.refresh(); selected = 0; grid.forceActiveFocus() }

    Timer {
        interval: 30000
        repeat: true
        running: root.visible
        onTriggered: root.reload()
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.sp4
        spacing: Theme.sp3

        ScreenHeader {
            Layout.fillWidth: true
            section: "pedidos"
            areaBound: true
            title: qsTr("Pedidos")
            subtitle: marketCtrl.pendingCount > 0 ? qsTr("%n por entregar", "", marketCtrl.pendingCount)
                                                  : qsTr("Lo que se cobró y falta por entregar")
            HelpButton { topic: "pedidos" }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: Theme.sp3

            // ---------- Pendientes ----------
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 618

                GridView {
                    id: grid
                    anchors.fill: parent
                    clip: true
                    readonly property int columns: Math.max(1, Math.floor(width / 230))
                    cellWidth: Math.floor(width / columns)
                    cellHeight: 182 + root.maxLines * 22 + (root.anyNote ? 46 : 0)
                    model: root.pending
                    keyNavigationEnabled: false
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar { }

                    Keys.onReturnPressed: root.deliverSelected()
                    Keys.onEnterPressed: root.deliverSelected()
                    Keys.onLeftPressed: root.move(-1)
                    Keys.onRightPressed: root.move(1)
                    Keys.onUpPressed: root.move(-columns)
                    Keys.onDownPressed: root.move(columns)

                    delegate: Item {
                        id: cell
                        readonly property int minutes: modelData.minutes
                        readonly property color waitColor: minutes > 20 ? Theme.danger : minutes > 10 ? Theme.warning : Theme.textMuted
                        width: grid.cellWidth
                        height: grid.cellHeight

                        Rectangle {
                            anchors.fill: parent
                            anchors.rightMargin: Theme.sp2
                            anchors.bottomMargin: Theme.sp2
                            radius: Theme.radiusLarge
                            color: Theme.surface
                            border.color: index === root.selected && grid.activeFocus ? Theme.section("pedidos") : Theme.border
                            border.width: index === root.selected && grid.activeFocus ? 3 : 1

                            Rectangle {
                                x: Theme.radiusLarge
                                y: 1
                                width: parent.width - 2 * Theme.radiusLarge
                                height: 4
                                color: root.serviceTone(modelData.service)
                            }

                            MouseArea {
                                anchors.fill: parent
                                onClicked: { root.selected = index; grid.forceActiveFocus() }
                            }

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: Theme.sp3
                                spacing: Theme.sp1

                                RowLayout {
                                    Layout.fillWidth: true
                                    Label {
                                        text: modelData.number
                                        font.pixelSize: 55
                                        font.bold: true
                                        color: Theme.section("pedidos")
                                    }
                                    Item { Layout.fillWidth: true }
                                    Rectangle {
                                        Layout.preferredHeight: 34
                                        Layout.preferredWidth: serviceRow.implicitWidth + 2 * Theme.sp2
                                        radius: Theme.radius
                                        color: root.serviceTone(modelData.service)
                                        Row {
                                            id: serviceRow
                                            anchors.centerIn: parent
                                            spacing: Theme.sp1
                                            AppIcon {
                                                name: modelData.service === "takeaway" ? "takeaway" : "here"
                                                onFill: true
                                                size: 18
                                                anchors.verticalCenter: parent.verticalCenter
                                            }
                                            Label {
                                                text: modelData.service === "takeaway" ? qsTr("LLEVAR") : qsTr("AQUÍ")
                                                color: Theme.onSection
                                                font.bold: true
                                            }
                                        }
                                    }
                                }
                                Label {
                                    Layout.fillWidth: true
                                    text: modelData.timeText + " · "
                                          + (cell.minutes > 20 ? qsTr("muy demorado: %1 min").arg(cell.minutes)
                                             : cell.minutes > 10 ? qsTr("demorado: %1 min").arg(cell.minutes)
                                                                 : qsTr("hace %1 min").arg(cell.minutes))
                                    color: cell.waitColor
                                    font.bold: cell.minutes > 10
                                    elide: Text.ElideRight
                                }
                                Label {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    text: modelData.itemsText
                                    font.pixelSize: Theme.fontSize + 1
                                    maximumLineCount: root.maxLines
                                    wrapMode: Text.Wrap
                                    verticalAlignment: Text.AlignTop
                                    elide: Text.ElideRight
                                    clip: true
                                }
                                Rectangle {
                                    visible: modelData.note !== ""
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 40
                                    radius: Theme.radiusSmall
                                    color: Theme.tint(Theme.warning, 0.18)
                                    border.color: Theme.warning
                                    Label {
                                        anchors.fill: parent
                                        anchors.margins: 4
                                        text: modelData.note
                                        font.bold: true
                                        font.pixelSize: Theme.fontSmall
                                        wrapMode: Text.Wrap
                                        maximumLineCount: 2
                                        elide: Text.ElideRight
                                        verticalAlignment: Text.AlignVCenter
                                    }
                                }
                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: Theme.sp2
                                    PrimaryButton {
                                        kind: "success"
                                        keepIcon: true
                                        iconName: "deliver"
                                        Layout.fillWidth: true
                                        implicitHeight: 42
                                        text: qsTr("Entregar")
                                        focusPolicy: Qt.NoFocus
                                        onClicked: root.deliver(modelData)
                                    }
                                    AppButton {
                                        tone: Theme.section("pedidos")
                                        iconName: "print"
                                        implicitHeight: 42
                                        text: qsTr("Comanda")
                                        focusPolicy: Qt.NoFocus
                                        onClicked: root.kitchenTicket(modelData)
                                        HelpTip { text: qsTr("Vuelve a sacar la comanda (impresora o PDF).") }
                                    }
                                }
                            }
                        }
                    }
                }

                EmptyState {
                    anchors.centerIn: parent
                    visible: root.pending.length === 0
                    iconName: Theme.sectionIcon("pedidos")
                    title: qsTr("No hay pedidos pendientes.")
                    hint: qsTr("Al cobrar productos de elaboración, el pedido aparece aquí.")
                }
            }

            // ---------- Entregados hoy ----------
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 382
                color: Theme.surface
                border.color: Theme.border
                radius: Theme.radius
                clip: true

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 1
                    spacing: 0

                    TableHeader {
                        Layout.fillWidth: true
                        section: "pedidos"
                        Label {
                            anchors.fill: parent
                            anchors.leftMargin: Theme.sp3
                            verticalAlignment: Text.AlignVCenter
                            text: qsTr("Entregados hoy (%1)").arg(root.delivered.length)
                            font.bold: true
                        }
                    }
                    ListView {
                        id: done
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: root.delivered
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: ScrollBar { }

                        delegate: Rectangle {
                            width: done.width
                            height: 58
                            color: index % 2 ? Theme.surfaceAlt : Theme.surface
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: Theme.sp3
                                anchors.rightMargin: Theme.sp2
                                spacing: Theme.sp2
                                Label {
                                    Layout.preferredWidth: 34
                                    text: modelData.number
                                    font.pixelSize: Theme.fontLarge
                                    font.bold: true
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 0
                                    Label {
                                        Layout.fillWidth: true
                                        text: modelData.serviceText + " · " + modelData.deliveredText
                                        font.pixelSize: Theme.fontSmall
                                        color: Theme.textMuted
                                        elide: Text.ElideRight
                                    }
                                    Label {
                                        Layout.fillWidth: true
                                        text: modelData.itemsText.split("\n").join(", ")
                                        elide: Text.ElideRight
                                    }
                                }
                                AppButton {
                                    tone: Theme.section("pedidos")
                                    iconName: "undo"
                                    text: qsTr("Deshacer")
                                    focusPolicy: Qt.NoFocus
                                    onClicked: root.undeliver(modelData)
                                    HelpTip { text: qsTr("Devuelve el pedido a pendientes, por si se marcó por error.") }
                                }
                            }
                        }

                        EmptyState {
                            parent: done
                            anchors.centerIn: parent
                            visible: done.count === 0
                            iconName: "deliver"
                            hint: qsTr("Todavía no se ha entregado ninguno.")
                        }
                    }
                }
            }
        }

        Label {
            Layout.fillWidth: true
            text: qsTr("Flechas: elegir pedido · Enter: entregar el elegido")
            color: Theme.textMuted
            font.pixelSize: Theme.fontSmall
            elide: Text.ElideRight
        }
    }
}
