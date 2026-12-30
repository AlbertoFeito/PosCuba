import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

Item {
    id: root
    readonly property var s: reportCtrl.summary
    // Mercado/Cafeteria e insumos: solo PosCuba Mercado.
    readonly property bool hasAreas: app.marketEdition === true
    readonly property var areas: [ { "key": "", "text": qsTr("Todo") }, { "key": "market", "text": qsTr("Mercado") },
                                   { "key": "cafe", "text": qsTr("Cafetería") } ]
    readonly property var orders: [ { "key": "qty", "text": qsTr("Cantidad") }, { "key": "revenue", "text": qsTr("Importe") },
                                    { "key": "profit", "text": qsTr("Ganancia") } ]

    // Con el filtro de area no caben los tres botones de orden: van en una lista.
    readonly property bool orderCombo: hasAreas

    // Ventana baja con el bloque de areas: el grafico se pliega para dejar sitio a las tablas.
    readonly property bool noChart: hasAreas && height < 660
    // Ventana media con el bloque de areas: el titulo del grafico va al lado y las barras usan todo el alto.
    readonly property bool sideHead: hasAreas && !noChart && height < 800

    function indexOfKey(list, key) {
        for (var i = 0; i < list.length; ++i) {
            if (list[i].key === key)
                return i
        }
        return 0
    }

    // Alto segun la fuente del sistema (en Windows es mas alta que en Linux), con una o dos lineas de detalle.
    readonly property int cardHeight: Math.ceil(24 + labelMetrics.height + valueMetrics.height
                                                + (cards[1].hint.indexOf("\n") > 0 ? 2 : 1) * hintMetrics.height)
    FontMetrics { id: labelMetrics; font.family: metricsLabel.font.family; font.pixelSize: Theme.fontSmall }
    FontMetrics { id: valueMetrics; font.family: metricsLabel.font.family; font.pixelSize: Theme.fontSize + 5; font.bold: true }
    FontMetrics { id: hintMetrics; font.family: metricsLabel.font.family; font.pixelSize: Theme.fontSmall - 1 }
    Label { id: metricsLabel; visible: false }

    // Las tarjetas se crean una sola vez y solo cambian sus textos: si este array fuera el modelo del Repeater,
    // se recrearian con cada dato nuevo y el layout podria dejarlas todas apiladas en x = 0.
    readonly property var cards: [
        { "tone": Theme.areaColor("market"), "label": qsTr("Ventas"), "value": String(root.s.salesCount || 0),
          "hint": (root.s.salesCount || 0) > 0 ? qsTr("promedio %1").arg(root.s.averageText) : "",
          "tip": qsTr("Cantidad de ventas del período y el ticket promedio (lo que gasta cada cliente).") },
        { "tone": Theme.areaColor("market"), "label": qsTr("Total vendido"), "value": root.s.totalText || "", "hint": [ root.s.discountText && root.s.discountText !== "0.00" ? qsTr("descuentos %1").arg(root.s.discountText) : "",
                                                                            (root.s.refundsCount || 0) > 0 ? qsTr("devoluciones %1").arg(root.s.refundsText) : "" ].filter(function(t) { return t !== "" }).join("\n"),
          "tip": qsTr("Suma de los totales cobrados, ya restados los descuentos y lo devuelto a clientes en el período.") },
        { "tone": Theme.success, "label": qsTr("Ganancia bruta"), "value": root.s.profitText || "", "hint": qsTr("margen %1 %").arg(root.s.marginPercent || 0),
          "tip": qsTr("Total vendido menos el costo de lo vendido (costo al momento de cada venta). El margen es la ganancia sobre el total.") },
        { "tone": Theme.section("gastos"), "label": qsTr("Gastos"), "value": root.s.expensesText || "", "hint": "",
          "tip": qsTr("Gastos del negocio en el período (alquiler, electricidad, salarios…). Se registran en Gastos.") },
        { "tone": Theme.success, "label": qsTr("Ganancia neta"), "value": root.s.netProfitText || "",
          "hint": root.s.hasWaste ? qsTr("merma %1").arg(root.s.wasteText) : "", "negative": root.s.netNegative === true,
          "tip": app.marketEdition ? qsTr("Ganancia bruta menos los gastos y menos la merma de elaboración (a costo): lo que realmente le queda al negocio.")
                                   : root.s.hasWaste ? qsTr("Ganancia bruta menos los gastos y menos la merma de elaboración (a costo): lo que realmente le queda al negocio.")
                                   : qsTr("Ganancia bruta menos los gastos: lo que realmente le queda al negocio.") },
        { "tone": Theme.section("caja"), "label": qsTr("Efectivo"), "value": root.s.cashText || "", "hint": "",
          "tip": qsTr("Cobrado en efectivo, convertido a la moneda base y sin el vuelto.") },
        { "tone": Theme.section("productos"), "label": qsTr("Transferencias"), "value": root.s.transferText || "", "hint": "",
          "tip": qsTr("Cobrado por transferencia.") },
        { "tone": Theme.section("clientes"), "label": qsTr("A crédito"), "value": root.s.creditText || "",
          "hint": root.s.hasCreditPayments ? qsTr("abonos %1").arg(root.s.creditPaymentsText) : "",
          "tip": qsTr("Vendido a crédito (fiado) en el período. Debajo, lo que los clientes abonaron de sus deudas.") }
    ]

    function notify(message, isError) {
        var w = ApplicationWindow.window
        if (w && w.showToast)
            w.showToast(message, isError)
    }

    function exported(r) {
        if (r.ok) {
            notify(qsTr("CSV guardado en %1").arg(r.path), false)
            openFolderButton.visible = true
        } else {
            notify(r.error, true)
        }
    }

    function applyRange() {
        var r = reportCtrl.setRange(fromField.text, toField.text)
        if (!r.ok)
            notify(r.error, true)
        syncFields()
    }

    onVisibleChanged: if (visible) { expenseCtrl.reload(); reportCtrl.refresh() }

    // Sin Connections: "function onX()" no existe en Qt 5.14 y la forma antigua avisa en Qt 6.
    function syncFields() {
        fromField.text = reportCtrl.fromText
        toField.text = reportCtrl.toText
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: root.height < 700 ? Theme.sp2 : Theme.sp3

        // ---- Periodo ----
        ColumnLayout {
            Layout.fillWidth: true
            spacing: Theme.sp2
            ScreenHeader {
                Layout.fillWidth: true
                section: "reportes"
                title: qsTr("Reportes")
                subtitle: qsTr("Ventas, ganancia y productos")
                RowLayout {
                    spacing: 6
                    AppTextField {
                        tone: Theme.section("reportes")
                        id: fromField
                        Layout.preferredWidth: 110
                        placeholderText: "dd/mm/aaaa"
                        text: reportCtrl.fromText
                        onAccepted: root.applyRange()
                        HelpTip { text: qsTr("Fecha inicial del rango (dd/mm/aaaa). Enter aplica.") }
                    }
                    Label { text: "–" }
                    AppTextField {
                        tone: Theme.section("reportes")
                        id: toField
                        Layout.preferredWidth: 110
                        placeholderText: "dd/mm/aaaa"
                        text: reportCtrl.toText
                        onAccepted: root.applyRange()
                        HelpTip { text: qsTr("Fecha final del rango, incluida (dd/mm/aaaa). Enter aplica.") }
                    }
                    AppButton { tone: Theme.section("reportes"); text: qsTr("Aplicar"); focusPolicy: Qt.NoFocus; onClicked: root.applyRange(); HelpTip { text: qsTr("Muestra el reporte del rango escrito a la izquierda.") } }
                }
                HelpButton { topic: "reportes" }
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                Repeater {
                    model: [
                        { "key": "today", "text": qsTr("Hoy") },
                        { "key": "yesterday", "text": qsTr("Ayer") },
                        { "key": "week", "text": qsTr("Esta semana") },
                        { "key": "month", "text": qsTr("Este mes") },
                        { "key": "lastMonth", "text": qsTr("Mes anterior") },
                        { "key": "last30", "text": qsTr("30 días") },
                        { "key": "year", "text": qsTr("Este año") }
                    ]
                    delegate: AppButton {
                        tone: Theme.section("reportes")
                        text: modelData.text
                        focusPolicy: Qt.NoFocus
                        highlighted: reportCtrl.preset === modelData.key
                        onClicked: { reportCtrl.setPreset(modelData.key); root.syncFields() }
                        HelpTip { text: qsTr("Período rápido. «Esta semana» empieza el lunes.") }
                    }
                }
                Item { Layout.fillWidth: true }
            }
        }

        // ---- Resumen ----
        GridLayout {
            Layout.fillWidth: true
            columns: Theme.compact ? 4 : 8
            rowSpacing: 10
            columnSpacing: 10
            Repeater {
                model: root.cards.length
                delegate: StatCard {
                    readonly property var card: root.cards[index]
                    Layout.fillWidth: true
                    Layout.preferredWidth: 100
                    implicitHeight: root.cardHeight
                    tone: card.tone
                    label: card.label
                    value: card.value
                    hint: card.hint
                    valueColor: card.negative === true ? Theme.danger : Theme.text
                    tip: card.tip
                }
            }
        }

        // Tienda con datos compartidos: los totales traen tambien lo de la Cafeteria.
        Label {
            visible: !root.hasAreas && text !== ""
            Layout.fillWidth: true
            text: root.s.cafeNoteText || ""
            wrapMode: Text.Wrap
            color: Theme.warning
            font.pixelSize: Theme.fontSmall
        }

        // ---- Mercado / Cafeteria y control de insumos ----
        RowLayout {
            visible: root.hasAreas
            Layout.fillWidth: true
            Layout.fillHeight: false   // un layout anidado crece solo si no se dice
            spacing: 10

            Repeater {
                model: 2
                delegate: Rectangle {
                    readonly property bool cafe: index === 1
                    readonly property color areaTone: Theme.areaColor(cafe ? "cafe" : "market")
                    Layout.preferredWidth: Theme.compact ? 215 : 290
                    Layout.fillHeight: true
                    implicitHeight: areaColumn.implicitHeight + 10
                    color: Theme.surface
                    border.color: Theme.border
                    radius: Theme.radius
                    Rectangle { width: 4; height: parent.height - 12; anchors.verticalCenter: parent.verticalCenter; x: 4; radius: 2; color: parent.areaTone }
                    Column {
                        id: areaColumn
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.leftMargin: 14
                        anchors.rightMargin: 8
                        anchors.verticalCenter: parent.verticalCenter
                        Label { text: parent.parent.cafe ? qsTr("Cafetería") : qsTr("Mercado"); color: parent.parent.areaTone; font.bold: true; font.pixelSize: Theme.fontSmall }
                        Label {
                            width: parent.width
                            text: qsTr("Vendido %1").arg((parent.parent.cafe ? root.s.cafeTotalText : root.s.marketTotalText) || "")
                            font.bold: true
                            elide: Text.ElideRight
                        }
                        Label {
                            width: parent.width
                            text: qsTr("Ganancia %1").arg((parent.parent.cafe ? root.s.cafeProfitText : root.s.marketProfitText) || "")
                            color: Theme.success
                            elide: Text.ElideRight
                        }
                    }
                    MouseArea {
                        id: areaHover
                        anchors.fill: parent
                        hoverEnabled: true
                        acceptedButtons: Qt.NoButton
                        ToolTip.visible: containsMouse
                        ToolTip.delay: 500
                        ToolTip.text: qsTr("Ya restados los descuentos y las devoluciones. Costo de lo vendido: %1")
                                          .arg((parent.cafe ? root.s.cafeCostText : root.s.marketCostText) || "")
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                implicitHeight: controlColumn.implicitHeight + 10
                color: Theme.surface
                border.color: Theme.border
                radius: Theme.radius
                Rectangle { width: 4; height: parent.height - 12; anchors.verticalCenter: parent.verticalCenter; x: 4; radius: 2; color: Theme.section("insumos") }
                Column {
                    id: controlColumn
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.leftMargin: 14
                    anchors.rightMargin: 8
                    anchors.verticalCenter: parent.verticalCenter
                    Label { text: qsTr("Control de insumos (a costo)"); color: Theme.section("insumos"); font.bold: true; font.pixelSize: Theme.fontSmall }
                    Label {
                        width: parent.width
                        text: root.s.controlText || ""
                        wrapMode: Text.Wrap
                        maximumLineCount: 3
                        elide: Text.ElideRight
                        color: root.s.differenceMore === true ? Theme.warning : Theme.text
                    }
                }
                MouseArea {
                    anchors.fill: parent
                    hoverEnabled: true
                    acceptedButtons: Qt.NoButton
                    ToolTip.visible: containsMouse
                    ToolTip.delay: 500
                    ToolTip.text: qsTr("Es un control aproximado: compara lo que salió para la cocina con el costo de lo vendido y botado. No se resta otra vez de la ganancia.")
                }
            }
        }

        // ---- Grafico ----
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: !root.hasAreas ? (root.height < 700 ? 112 : 190)
                                    : root.noChart ? 46 : root.height < 800 ? 130 : 190
            color: Theme.surface
            border.color: Theme.border
            radius: Theme.radius

            GridLayout {
                anchors.fill: parent
                anchors.margins: root.noChart ? 4 : root.sideHead || root.height < 700 ? Theme.sp2 : 12
                columns: root.sideHead ? 2 : 1
                columnSpacing: Theme.sp3
                rowSpacing: root.height < 700 ? 2 : 6

                GridLayout {
                    Layout.fillWidth: !root.sideHead
                    Layout.fillHeight: false
                    Layout.alignment: Qt.AlignTop
                    columns: root.sideHead ? 1 : 3
                    Label { text: qsTr("Ventas por período"); font.bold: true; Layout.fillWidth: true; HelpTip { text: qsTr("Barras con el total de cada día, semana o mes. Deja el mouse sobre una barra para ver su detalle.") } }
                    Label {
                        visible: reportCtrl.effectiveGroup !== reportCtrl.groupBy
                        text: qsTr("Agrupado por %1 (rango largo)").arg(reportCtrl.effectiveGroup === "week" ? qsTr("semana") : qsTr("mes"))
                        color: Theme.textMuted
                        font.pixelSize: Theme.fontSmall
                    }
                    Row {
                      spacing: 5
                      Repeater {
                        model: [ { "key": "day", "text": qsTr("Día") }, { "key": "week", "text": qsTr("Semana") }, { "key": "month", "text": qsTr("Mes") } ]
                        delegate: AppButton {
                            tone: Theme.section("reportes")
                            text: modelData.text
                            focusPolicy: Qt.NoFocus
                            highlighted: reportCtrl.effectiveGroup === modelData.key
                            onClicked: reportCtrl.setGroupBy(modelData.key)
                            HelpTip { text: qsTr("Agrupa el gráfico y la tabla. En rangos largos se agrupa solo por semana o por mes.") }
                        }
                      }
                    }
                }

                Item {
                    id: chart
                    visible: !root.noChart
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    readonly property int n: Math.max(1, reportCtrl.periods.length)
                    readonly property real slot: width / n
                    readonly property bool showLabels: slot >= 34

                    Rectangle { anchors.bottom: parent.bottom; anchors.bottomMargin: 18; width: parent.width; height: 1; color: Theme.border }

                    Repeater {
                        model: reportCtrl.periods
                        delegate: Item {
                            x: index * chart.slot
                            width: chart.slot
                            height: chart.height

                            Rectangle {
                                id: bar
                                anchors.horizontalCenter: parent.horizontalCenter
                                anchors.bottom: parent.bottom
                                anchors.bottomMargin: 19
                                width: Math.max(2, Math.min(42, chart.slot * 0.7))
                                height: reportCtrl.maxPeriodTotal > 0
                                        ? Math.max(modelData.total > 0 ? 2 : 0, (parent.height - 40) * modelData.total / reportCtrl.maxPeriodTotal)
                                        : 0
                                radius: 2
                                color: hover.containsMouse ? Qt.lighter(Theme.section("reportes"), 1.2) : Theme.section("reportes")
                            }
                            Label {
                                anchors.horizontalCenter: parent.horizontalCenter
                                anchors.bottom: bar.top
                                anchors.bottomMargin: 2
                                visible: hover.containsMouse || (chart.slot >= 70 && modelData.total > 0)
                                text: modelData.totalText
                                font.pixelSize: Theme.fontSmall - 2
                                color: Theme.textMuted
                            }
                            Label {
                                anchors.horizontalCenter: parent.horizontalCenter
                                anchors.bottom: parent.bottom
                                visible: chart.showLabels || index % Math.ceil(34 / Math.max(1, chart.slot)) === 0
                                text: modelData.label
                                font.pixelSize: Theme.fontSmall - 2
                                color: Theme.textMuted
                            }
                            MouseArea {
                                id: hover
                                anchors.fill: parent
                                hoverEnabled: true
                                ToolTip.visible: containsMouse
                                ToolTip.text: qsTr("%1: %2 · %3 venta(s) · ganancia %4").arg(modelData.label).arg(modelData.totalText)
                                                  .arg(modelData.salesCount).arg(modelData.profitText)
                            }
                        }
                    }

                    Label {
                        anchors.centerIn: parent
                        visible: reportCtrl.maxPeriodTotal <= 0
                        text: qsTr("No hay ventas en este período.")
                        color: Theme.textMuted
                    }
                }
            }
        }

        // ---- Tablas ----
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 12

            // Periodos
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 5
                color: Theme.surface
                border.color: Theme.border
                radius: Theme.radius
                clip: true

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 1
                    spacing: 0
                    TableHeader {
                        section: "reportes"
                        Layout.fillWidth: true
                        height: 34
                        Row {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 10
                            Label { width: periodList.colLabel; height: parent.height; verticalAlignment: Text.AlignVCenter; text: qsTr("Período"); font.bold: true; color: Theme.textMuted }
                            Label { width: Theme.col(60); height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Ventas"); font.bold: true; color: Theme.textMuted }
                            Label { width: Theme.col(100); height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Total"); font.bold: true; color: Theme.textMuted }
                            Label { width: Theme.col(100); height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Ganancia"); font.bold: true; color: Theme.textMuted }
                            Label {
                                width: Theme.col(90); height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight
                                text: qsTr("Gastos"); font.bold: true; color: Theme.textMuted
                                HelpTip { text: qsTr("Gastos registrados en cada período (por su fecha).") }
                            }
                        }
                    }
                    ListView {
                        id: periodList
                        readonly property int colLabel: Math.max(Theme.compact ? 80 : 90, width - 20 - Theme.col(60) - Theme.col(290))
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: reportCtrl.periods
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: ScrollBar { }
                        delegate: Rectangle {
                            width: periodList.width
                            height: 32
                            color: index % 2 ? Theme.surfaceAlt : Theme.surface
                            opacity: modelData.salesCount > 0 ? 1.0 : 0.55
                            Row {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 10
                                Label { width: periodList.colLabel; height: parent.height; verticalAlignment: Text.AlignVCenter; text: modelData.label }
                                Label { width: Theme.col(60); height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: modelData.salesCount }
                                Label { width: Theme.col(100); height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: modelData.totalText; font.bold: true }
                                Label {
                                    width: Theme.col(100); height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight
                                    text: modelData.profitText
                                    color: modelData.profitNegative ? Theme.danger : Theme.success
                                }
                                Label {
                                    width: Theme.col(90); height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight
                                    text: modelData.expensesText
                                    color: Theme.textMuted
                                }
                            }
                        }
                    }
                }
            }

            // Productos mas vendidos
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 5
                color: Theme.surface
                border.color: Theme.border
                radius: Theme.radius
                clip: true

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 1
                    spacing: 0
                    RowLayout {
                        Layout.fillWidth: true
                        Layout.margins: 6
                        Label { text: Theme.compact ? qsTr("Más vendidos") : qsTr("Productos más vendidos"); font.bold: true; elide: Text.ElideRight; Layout.leftMargin: 4; Layout.fillWidth: true; HelpTip { text: qsTr("Productos vendidos en el período. Importes antes del descuento general de cada venta.") } }
                        AppComboBox {
                            visible: root.hasAreas
                            tone: Theme.section("reportes")
                            Layout.preferredWidth: Theme.compact ? 120 : 140
                            focusPolicy: Qt.NoFocus
                            model: root.areas.map(function(a) { return a.text })
                            currentIndex: root.indexOfKey(root.areas, reportCtrl.topArea)
                            onActivated: reportCtrl.setTopArea(root.areas[currentIndex].key)
                            HelpTip { text: qsTr("Muestra todo, solo el mercado o solo la cafetería.") }
                        }
                        AppComboBox {
                            visible: root.orderCombo
                            tone: Theme.section("reportes")
                            Layout.preferredWidth: 125
                            focusPolicy: Qt.NoFocus
                            model: root.orders.map(function(o) { return o.text })
                            currentIndex: root.indexOfKey(root.orders, reportCtrl.topOrder)
                            onActivated: reportCtrl.setTopOrder(root.orders[currentIndex].key)
                            HelpTip { text: qsTr("Ordena la lista por cantidad vendida, por importe o por ganancia.") }
                        }
                        Label { visible: !Theme.compact && !root.orderCombo; text: qsTr("Ordenar:"); color: Theme.textMuted; font.pixelSize: Theme.fontSmall }
                        Repeater {
                            model: root.orderCombo ? [] : root.orders
                            delegate: AppButton {
                                tone: Theme.section("reportes")
                                text: modelData.text
                                focusPolicy: Qt.NoFocus
                                highlighted: reportCtrl.topOrder === modelData.key
                                onClicked: reportCtrl.setTopOrder(modelData.key)
                                HelpTip { text: qsTr("Ordena la lista por cantidad vendida, por importe o por ganancia.") }
                            }
                        }
                    }
                    TableHeader {
                        section: "reportes"
                        Layout.fillWidth: true
                        height: 30
                        Row {
                            anchors.fill: parent
                            anchors.leftMargin: productList.leftPad
                            anchors.rightMargin: 10
                            Label { visible: !Theme.compact; width: 30; height: parent.height; verticalAlignment: Text.AlignVCenter; text: "#"; font.bold: true; color: Theme.textMuted }
                            Label { width: productList.colName; height: parent.height; verticalAlignment: Text.AlignVCenter; text: qsTr("Producto"); font.bold: true; color: Theme.textMuted }
                            Label { width: Theme.col(100); height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Cantidad"); font.bold: true; color: Theme.textMuted }
                            Label { width: Theme.col(110); height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Importe"); font.bold: true; color: Theme.textMuted }
                            Label { width: Theme.col(110); height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: qsTr("Ganancia"); font.bold: true; color: Theme.textMuted }
                        }
                    }
                    ListView {
                        id: productList
                        // En "Todo" cada fila lleva al borde la letra y el color de su area.
                        readonly property bool tagged: root.hasAreas && reportCtrl.topArea === ""
                        readonly property int leftPad: tagged ? 18 : 10
                        readonly property int colName: Math.max(Theme.compact ? 80 : 120, width - 10 - leftPad - (Theme.compact ? 0 : 30) - Theme.col(320))
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: reportCtrl.products
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: ScrollBar { }
                        delegate: Rectangle {
                            width: productList.width
                            height: 32
                            color: index % 2 ? Theme.surfaceAlt : Theme.surface
                            Rectangle {
                                visible: productList.tagged && modelData.area !== ""
                                x: 1
                                width: 14
                                height: parent.height - 6
                                anchors.verticalCenter: parent.verticalCenter
                                radius: 3
                                color: visible ? Theme.areaColor(modelData.area) : "transparent"
                                Label {
                                    anchors.centerIn: parent
                                    text: modelData.area === "cafe" ? qsTr("C") : qsTr("M")
                                    color: Theme.onSection
                                    font.pixelSize: Theme.fontSmall - 2
                                    font.bold: true
                                }
                                MouseArea {
                                    id: tagHover
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    ToolTip.visible: containsMouse
                                    ToolTip.text: Theme.areaName(modelData.area)
                                }
                            }
                            Row {
                                anchors.fill: parent
                                anchors.leftMargin: productList.leftPad
                                anchors.rightMargin: 10
                                Label { visible: !Theme.compact; width: 30; height: parent.height; verticalAlignment: Text.AlignVCenter; text: index + 1; color: Theme.textMuted }
                                Label { width: productList.colName; height: parent.height; verticalAlignment: Text.AlignVCenter; text: modelData.name; elide: Text.ElideRight }
                                Label { width: Theme.col(100); height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: modelData.qtyText + " " + modelData.unit }
                                Label { width: Theme.col(110); height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; text: modelData.revenueText; font.bold: true }
                                Label {
                                    width: Theme.col(110); height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight
                                    text: modelData.profitText
                                    color: modelData.profitNegative ? Theme.danger : Theme.success
                                }
                            }
                        }
                        EmptyState {
                            parent: productList
                            iconName: Theme.sectionIcon("reportes")
                            anchors.centerIn: parent
                            visible: productList.count === 0
                            hint: qsTr("Sin ventas en este período.")
                        }
                    }
                }
            }
        }

        // ---- Exportar ----
        RowLayout {
            Layout.fillWidth: true
            Label { text: qsTr("Exportar CSV:"); color: Theme.textMuted }
            AppButton { tone: Theme.section("reportes"); text: qsTr("Ventas por período"); focusPolicy: Qt.NoFocus; onClicked: root.exported(reportCtrl.exportPeriods()); HelpTip { text: qsTr("Guarda en CSV la tabla de ventas por período (total, descuentos, costo y ganancia).") } }
            AppButton { tone: Theme.section("reportes"); text: qsTr("Productos"); focusPolicy: Qt.NoFocus; onClicked: root.exported(reportCtrl.exportProducts()); HelpTip { text: qsTr("Guarda en CSV los productos vendidos con cantidad, importe, costo y ganancia.") } }
            AppButton { tone: Theme.section("reportes"); text: qsTr("Detalle de ventas"); focusPolicy: Qt.NoFocus; onClicked: root.exported(reportCtrl.exportSales()); HelpTip { text: qsTr("Guarda en CSV una fila por venta: fecha, cajero, totales, costo, ganancia, efectivo y transferencia.") } }
            AppButton {
                tone: Theme.section("reportes")
                iconName: "folder"
                id: openFolderButton
                visible: false
                text: qsTr("Abrir carpeta")
                focusPolicy: Qt.NoFocus
                onClicked: reportCtrl.openFolder()
            }
            Item { Layout.fillWidth: true }
            Label { visible: !Theme.compact; text: qsTr("Formato:"); color: Theme.textMuted }
            AppComboBox {
                tone: Theme.section("reportes")
                Layout.preferredWidth: Theme.compact ? 175 : 230
                focusPolicy: Qt.NoFocus
                model: [qsTr("Excel en español (;)"), qsTr("Estándar (,)")]
                HelpTip {
                    text: qsTr("Excel en español: separador punto y coma y coma decimal. Estándar: coma y punto decimal (Excel en inglés, LibreOffice). Si el archivo se abre en una sola columna, usa el otro.")
                }
                currentIndex: reportCtrl.csvFormat === "std" ? 1 : 0
                onActivated: reportCtrl.setCsvFormat(currentIndex === 1 ? "std" : "es")
            }
        }
        Label {
            visible: root.height >= (root.hasAreas ? 800 : 700)   // tambien lo dice la ayuda de "Mas vendidos"
            text: qsTr("Los importes por producto son antes de los descuentos aplicados a la venta completa.")
            color: Theme.textMuted
            font.pixelSize: Theme.fontSmall - 1
        }
    }
}
