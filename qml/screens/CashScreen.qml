import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

Item {
    id: root

    readonly property bool interactive: visible && !openCashDialog.visible && !movementDialog.visible
                                        && !closeDialog.visible && !leftoversDialog.visible
    readonly property var s: cashCtrl.summary

    // Las tarjetas se crean una sola vez y solo cambian sus textos: si este array fuera el modelo del Repeater,
    // se recrearian con cada dato nuevo y el layout podria dejarlas todas apiladas en x = 0.
    readonly property var cards: [
        { "tone": Theme.areaColor("market"), "label": qsTr("Ventas"), "value": String(root.s.salesCount || 0),
          "tip": qsTr("Cantidad de ventas desde que se abrió la caja.") },
        { "tone": Theme.areaColor("market"), "label": qsTr("Total vendido"), "value": root.s.salesTotalText || "",
          "tip": qsTr("Suma de las ventas en la moneda base, con los descuentos ya restados.") },
        { "tone": Theme.section("productos"), "label": qsTr("Transferencias"), "value": root.s.transferText || "",
          "tip": qsTr("Cobrado por transferencia. No está en la gaveta.") },
        { "tone": Theme.section("caja"), "label": qsTr("Efectivo por ventas"), "value": root.s.cashSalesText || "",
          "tip": qsTr("Cobrado en efectivo (todas las monedas convertidas a la base), ya restado el vuelto.") },
        { "tone": Theme.section("inventario"), "label": qsTr("Ingresos manuales"), "value": root.s.movementsInText || "",
          "tip": qsTr("Dinero agregado a la gaveta con el botón Ingreso.") },
        { "tone": Theme.section("gastos"), "label": qsTr("Retiros"), "value": root.s.movementsOutText || "",
          "tip": qsTr("Dinero sacado de la gaveta con el botón Retiro.") },
        { "tone": Theme.section(Theme.areas ? "gastos" : "pedidos"), "label": qsTr("Devoluciones"),
          "value": (root.s.refundsCount || 0) > 0 ? root.s.refundsText + "  (" + root.s.refundsCount + ")" : "0.00",
          "tip": qsTr("Dinero devuelto a clientes en esta caja (efectivo y transferencia). Ya está restado del total vendido y del efectivo esperado.") },
        { "tone": Theme.section("clientes"), "label": qsTr("A crédito (fiado)"), "value": root.s.creditSalesText || "0.00",
          "tip": qsTr("Vendido a crédito en esta caja: está en el total vendido pero no entró dinero.") },
        { "tone": Theme.section("compras"), "label": qsTr("Abonos de clientes"), "value": root.s.creditPaymentsText || "0.00",
          "tip": qsTr("Lo que pagaron los clientes de sus deudas en esta caja. Los abonos en efectivo suman al efectivo esperado.")
                 + (root.s.creditPaymentsDetail ? " " + root.s.creditPaymentsDetail : "") },
        { "tone": Theme.success, "label": qsTr("Ganancia estimada"), "value": root.s.profitText || "", "adminOnly": true,
          "tip": qsTr("Total vendido menos el costo de los productos vendidos. Sin costo cargado, toda la venta cuenta como ganancia.") }
    ]

    function notify(message, isError) {
        var w = ApplicationWindow.window
        if (w && w.showToast)
            w.showToast(message, isError)
    }

    // En Mercado, antes del arqueo se anota la merma y se avisa de los pedidos sin entregar.
    function requestClose() {
        if (app.marketEdition) {
            marketCtrl.refresh()
            if (marketCtrl.hasLeftovers || marketCtrl.pendingCount > 0) {
                leftoversDialog.openForClose()
                return
            }
        }
        closeDialog.openNew()
    }

    onVisibleChanged: if (visible) cashCtrl.refresh()

    Shortcut { sequence: "F8"; enabled: root.interactive && !cashCtrl.isOpen; onActivated: openCashDialog.openNew() }
    Shortcut { sequence: "F9"; enabled: root.interactive && cashCtrl.isOpen; onActivated: root.requestClose() }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 16

        ScreenHeader {
            Layout.fillWidth: true
            section: "caja"
            title: qsTr("Caja")
            subtitle: cashCtrl.isOpen ? qsTr("Caja abierta") : qsTr("Caja cerrada")
            subtitleColor: cashCtrl.isOpen ? Theme.success : Theme.warning
            HelpButton { topic: "caja" }
            // Sin hijos que cambien de visible: un RowLayout oculto (otra pantalla) no se reacomoda
            // al volver si un hijo aparecio o desaparecio mientras tanto (Qt 6.4).
            AppButton {
                tone: Theme.section("caja")
                iconName: "download"
                enabled: cashCtrl.isOpen
                text: qsTr("Ingreso")
                focusPolicy: Qt.NoFocus
                onClicked: movementDialog.openFor(false)
                HelpTip { text: qsTr("Registra dinero que entra a la gaveta sin ser una venta (por ejemplo, cambio adicional).") }
            }
            AppButton {
                tone: Theme.section("caja")
                iconName: "upload"
                enabled: cashCtrl.isOpen
                text: qsTr("Retiro")
                focusPolicy: Qt.NoFocus
                onClicked: movementDialog.openFor(true)
                HelpTip { text: qsTr("Registra dinero que sale de la gaveta: pago a un proveedor, depósito, gasto. Pide el motivo.") }
            }
            PrimaryButton {
                tone: Theme.section("caja")
                text: cashCtrl.isOpen ? qsTr("Cerrar caja (F9)") : qsTr("Abrir caja (F8)")
                focusPolicy: Qt.NoFocus
                onClicked: cashCtrl.isOpen ? root.requestClose() : openCashDialog.openNew()
                HelpTip {
                    text: cashCtrl.isOpen ? qsTr("Arqueo: cuentas el efectivo de cada moneda y el programa calcula si sobra o falta. Hace un respaldo automático.")
                                          : qsTr("Empieza el turno con el efectivo inicial de la gaveta. Sin caja abierta no se puede vender.")
                }
            }
        }

        // ---- Caja abierta ----
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: openInfo.implicitHeight + 32
            color: Theme.surface
            border.color: Theme.border
            radius: Theme.radius

            ColumnLayout {
                id: openInfo
                anchors.fill: parent
                anchors.margins: 16
                spacing: 12

                Label {
                    visible: !cashCtrl.isOpen
                    text: qsTr("La caja está cerrada. Ábrela para empezar a vender.")
                    color: Theme.textMuted
                }

                Label {
                    visible: cashCtrl.isOpen
                    text: qsTr("Abierta el %1 por %2 · Fondo inicial %3").arg(root.s.openedAt || "")
                                                                         .arg(root.s.openedBy || "")
                                                                         .arg(root.s.openingText || "")
                    color: Theme.textMuted
                }

                GridLayout {
                    visible: cashCtrl.isOpen
                    Layout.fillWidth: true
                    columns: 5
                    columnSpacing: 12
                    rowSpacing: 12

                    Repeater {
                        model: root.cards.length
                        delegate: StatCard {
                            readonly property var card: root.cards[index]
                            // El cajero no ve ganancias. Se oculta con opacidad y va la ultima: cambiar "visible"
                            // con la pantalla oculta dejaria las tarjetas encimadas (Qt 6.4).
                            readonly property bool allowed: card.adminOnly !== true || app.isAdmin
                            opacity: allowed ? 1 : 0
                            enabled: allowed
                            Layout.fillWidth: true
                            Layout.preferredWidth: 100
                            implicitHeight: 66
                            color: Theme.surfaceAlt
                            tone: card.tone
                            label: card.label
                            value: card.value
                            tip: allowed ? card.tip : ""
                        }
                    }
                }

                Label {
                    visible: cashCtrl.isOpen
                    text: qsTr("Efectivo esperado en la gaveta")
                    font.bold: true
                    HelpTip { text: qsTr("Lo que debería haber en la gaveta por moneda: fondo inicial + efectivo de ventas − vuelto + ingresos − retiros.") }
                }
                Flow {
                    visible: cashCtrl.isOpen
                    Layout.fillWidth: true
                    spacing: 12
                    Repeater {
                        model: root.s.expected || []
                        delegate: Rectangle {
                            width: 220
                            height: 64
                            radius: Theme.radius
                            color: Theme.sectionSoft("caja")
                            border.color: Theme.section("caja")
                            Column {
                                anchors.fill: parent
                                anchors.margins: 10
                                Label { text: modelData.currency; color: Theme.textMuted; font.pixelSize: Theme.fontSmall }
                                Label { text: modelData.expectedText; font.pixelSize: Theme.fontSize + 7; font.bold: true }
                            }
                        }
                    }
                }
            }
        }

        // ---- Historial ----
        Label { text: qsTr("Cierres anteriores"); font.bold: true; font.pixelSize: Theme.fontSize + 1; HelpTip { text: qsTr("Historial de cierres. Diferencia en verde: cuadró; en rojo: faltó dinero; en amarillo: sobró.") } }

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
                    section: "caja"
                    Layout.fillWidth: true
                    height: 34
                    Row {
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 12
                        Label { width: Theme.col(170); height: parent.height; verticalAlignment: Text.AlignVCenter; text: qsTr("Apertura"); font.bold: true; color: Theme.textMuted }
                        Label { width: Theme.col(170); height: parent.height; verticalAlignment: Text.AlignVCenter; text: qsTr("Cierre"); font.bold: true; color: Theme.textMuted }
                        Label { width: historyList.userWidth; height: parent.height; verticalAlignment: Text.AlignVCenter; text: qsTr("Usuario"); font.bold: true; color: Theme.textMuted }
                        Label { width: Theme.col(130); height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Esperado"); font.bold: true; color: Theme.textMuted }
                        Label { width: Theme.col(130); height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Contado"); font.bold: true; color: Theme.textMuted }
                        Label { width: Theme.col(130); height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Diferencia"); font.bold: true; color: Theme.textMuted }
                    }
                }

                ListView {
                    id: historyList
                    readonly property int userWidth: Math.max(100, width - 24 - Theme.col(170) - Theme.col(170) - 3 * Theme.col(130))
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    model: cashCtrl.history
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar { }

                    delegate: Rectangle {
                        width: historyList.width
                        height: Theme.rowHeight
                        color: index % 2 ? Theme.surfaceAlt : Theme.surface
                        Row {
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 12
                            Label { width: Theme.col(170); height: parent.height; verticalAlignment: Text.AlignVCenter; text: modelData.openedAt }
                            Label { width: Theme.col(170); height: parent.height; verticalAlignment: Text.AlignVCenter; text: modelData.closedAt }
                            Label { width: historyList.userWidth; height: parent.height; verticalAlignment: Text.AlignVCenter; text: modelData.openedBy; elide: Text.ElideRight }
                            Label { width: Theme.col(130); height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: modelData.expectedText }
                            Label { width: Theme.col(130); height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: modelData.countedText }
                            Label {
                                width: Theme.col(130); height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight
                                text: modelData.differenceText
                                font.bold: true
                                color: modelData.differenceCents === 0 ? Theme.success
                                       : (modelData.differenceCents < 0 ? Theme.danger : Theme.warning)
                            }
                        }
                    }

                    EmptyState {
                        parent: historyList
                        iconName: Theme.sectionIcon("caja")
                        anchors.centerIn: parent
                        visible: historyList.count === 0
                        hint: qsTr("Todavía no hay cierres.")
                    }
                }
            }
        }
    }

    OpenCashDialog {
        id: openCashDialog
        onCashOpened: root.notify(qsTr("Caja abierta."), false)
    }

    CashMovementDialog {
        id: movementDialog
        onDone: root.notify(movementDialog.withdrawal ? qsTr("Retiro registrado.") : qsTr("Ingreso registrado."), false)
    }

    CloseCashDialog {
        id: closeDialog
    }

    LeftoversDialog {
        id: leftoversDialog
        onProceed: closeDialog.openNew()
    }
}
