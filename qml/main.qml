import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import QtQuick.Window 2.12
import "theme"
import "components"
import "screens"

ApplicationWindow {
    id: window

    // Indices de pagina (orden del StackLayout)
    readonly property int pageSale: 0
    readonly property int pageProducts: 1
    readonly property int pageInventory: 2
    readonly property int pageCash: 3
    readonly property int pageReports: 4
    readonly property int pageSettings: 5
    readonly property int pageUsers: 6
    readonly property int pageBackups: 7
    readonly property int pageStatus: 8
    readonly property int pageCustomers: 9
    readonly property int pageExpenses: 10
    readonly property int pagePurchases: 11
    readonly property int pageOrders: 12
    readonly property int pageKitchen: 13
    readonly property int pageSupplies: 14
    // La edicion Mercado tiene dos areas: Mercado y Cafeteria.
    readonly property bool market: app.marketEdition === true
    readonly property bool cafe: market && areaCtrl.area === "cafe"
    readonly property bool cafeAllowed: market && areaCtrl.allowedAreas.indexOf("cafe") >= 0
    readonly property color areaColor: Theme.areaColor(cafe ? "cafe" : "market")
    readonly property color neutral: Theme.section("estado")
    property int currentPage: app.dbReady ? pageSale : pageStatus

    readonly property bool working: app.dbReady && app.loggedIn
    readonly property bool admin: working && app.isAdmin
    // Un cajero nunca ve paginas de administrador aunque currentPage apunte a una, y las
    // paginas de la cafeteria solo se abren con esa area.
    readonly property int shownPage: !app.dbReady ? pageStatus
                                     : (cafeOnly(currentPage) && !cafe)
                                       || (!app.isAdmin && currentPage !== pageSale && currentPage !== pageCash
                                           && currentPage !== pageCustomers && !cafeOnly(currentPage))
                                       ? pageSale : currentPage
    // Paginas de un area (el resto son comunes y van en tono neutro).
    readonly property bool areaPage: market && (shownPage === pageSale || shownPage === pageProducts
                                                || shownPage === pageInventory || shownPage === pagePurchases
                                                || cafeOnly(shownPage))

    function cafeOnly(page) {
        return page === pageOrders || page === pageKitchen || page === pageSupplies
    }

    // Seccion del manual para lo que se ve ahora (F1). Los dialogos la cambian con help.enter/leave.
    readonly property string pageTopic: !app.dbReady ? "problemas"
                                        : !app.loggedIn ? (app.needsSetup ? "inicio" : "sesion")
                                        : [ "venta", "productos", "inventario", "caja", "reportes",
                                            settingsScreen.helpTopic, "usuarios", "respaldos", "problemas",
                                            "clientes", "gastos", "compras", "pedidos", "elaboracion",
                                            "elaboracion" ][shownPage]
    onPageTopicChanged: help.pageTopic = pageTopic

    function openHelp(topic) {
        helpDialog.openAt(topic && topic !== "" ? topic : help.topic)
    }

    function showToast(message, isError) {
        toast.show(message, isError)
    }

    function go(page) {
        // Pedidos, Raciones e Insumos cambian a la cafeteria.
        if (cafeOnly(page)) {
            if (!cafeAllowed)
                return
            areaCtrl.area = "cafe"
        }
        currentPage = page
    }

    function logout() {
        saleCtrl.clearCart()
        app.logout()
        currentPage = pageSale
    }

    visible: true
    width: 1366
    height: 768
    minimumWidth: 1024
    minimumHeight: 640
    readonly property string editionName: app.editionName ? app.editionName : qsTr("PosCuba")

    title: app.loggedIn ? qsTr("%1 %2 · %3").arg(editionName).arg(app.appVersion).arg(app.userName)
                        : qsTr("%1 %2").arg(editionName).arg(app.appVersion)
    color: Theme.bg
    font.pixelSize: Theme.fontSize

    palette.window: Theme.bg
    palette.windowText: Theme.text
    palette.base: Theme.surface
    palette.alternateBase: Theme.surfaceAlt
    palette.text: Theme.text
    palette.button: Theme.surfaceAlt
    palette.buttonText: Theme.text
    palette.brightText: Theme.accentText
    palette.highlight: Theme.accent
    palette.highlightedText: Theme.accentText
    palette.light: Theme.surface
    palette.midlight: Theme.surfaceAlt
    palette.mid: Theme.border
    palette.dark: Theme.border
    palette.shadow: Theme.dark ? "#000000" : "#9aa0a6"
    palette.toolTipBase: Theme.surface
    palette.toolTipText: Theme.text

    Component.onCompleted: {
        help.pageTopic = pageTopic
        Theme.areas = Qt.binding(function() { return window.market })
        Theme.area = Qt.binding(function() { return areaCtrl.area })
        // Si la pantalla abierta no existe en la otra area, va a Venta de esa area.
        areaCtrl.areaChanged.connect(function() {
            if (areaCtrl.area !== "cafe" && window.cafeOnly(window.currentPage))
                window.currentPage = window.pageSale
        })
        Theme.compact = Qt.binding(function() { return window.width < 1280 })
        Theme.dark = Qt.binding(function() { return app.darkTheme })
        // placeholderText solo existe en el palette de Qt 6; en Qt 5 Fusion lo deriva del color del texto.
        if (palette.placeholderText !== undefined)
            palette.placeholderText = Qt.binding(function() { return Theme.textMuted })
    }

    Shortcut { sequence: "Ctrl+Q"; onActivated: Qt.quit() }
    // ApplicationShortcut: funciona tambien con un dialogo abierto y abre su seccion.
    Shortcut {
        sequence: "F1"
        context: Qt.ApplicationShortcut
        enabled: !helpDialog.visible
        onActivated: window.openHelp("")
    }
    Shortcut { sequence: "Ctrl+M"; enabled: window.working && areaCtrl.canSwitch; onActivated: areaCtrl.toggle() }
    Shortcut { sequence: "Ctrl+1"; enabled: window.working; onActivated: window.go(window.pageSale) }
    Shortcut { sequence: "Ctrl+2"; enabled: window.admin; onActivated: window.go(window.pageProducts) }
    Shortcut { sequence: "Ctrl+3"; enabled: window.admin; onActivated: window.go(window.pageInventory) }
    Shortcut { sequence: "Ctrl+4"; enabled: window.working; onActivated: window.go(window.pageCash) }
    Shortcut { sequence: "Ctrl+5"; enabled: window.admin; onActivated: window.go(window.pageReports) }
    Shortcut { sequence: "Ctrl+6"; enabled: window.admin; onActivated: window.go(window.pageSettings) }
    Shortcut { sequence: "Ctrl+7"; enabled: window.admin; onActivated: window.go(window.pageUsers) }
    Shortcut { sequence: "Ctrl+8"; enabled: window.admin; onActivated: window.go(window.pageBackups) }
    Shortcut { sequence: "Ctrl+9"; enabled: window.admin || !app.dbReady; onActivated: window.go(window.pageStatus) }
    Shortcut { sequence: "Ctrl+Shift+C"; enabled: window.working; onActivated: window.go(window.pageCustomers) }
    Shortcut { sequence: "Ctrl+Shift+G"; enabled: window.admin; onActivated: window.go(window.pageExpenses) }
    Shortcut { sequence: "Ctrl+Shift+P"; enabled: window.admin; onActivated: window.go(window.pagePurchases) }
    Shortcut { sequence: "Ctrl+Shift+O"; enabled: window.working && window.cafeAllowed; onActivated: window.go(window.pageOrders) }
    Shortcut { sequence: "Ctrl+Shift+E"; enabled: window.working && window.cafeAllowed; onActivated: window.go(window.pageKitchen) }
    Shortcut { sequence: "Ctrl+Shift+I"; enabled: window.working && window.cafeAllowed; onActivated: window.go(window.pageSupplies) }
    Shortcut { sequence: "Ctrl+L"; enabled: window.working; onActivated: window.logout() }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            id: sidebar
            Layout.fillHeight: true
            Layout.preferredWidth: Theme.compact ? 176 : 222
            // Matiz muy suave del area abierta.
            color: window.market && window.working ? Theme.mix(Theme.sidebar, window.areaColor, Theme.dark ? 0.07 : 0.09)
                                                   : Theme.sidebar

            // Ventanas bajas: titulos de grupo y filas mas apretados para que quepan las 15 entradas.
            readonly property bool low: window.height < (window.market ? 740 : 700)
            // Alto de cada entrada segun el sitio que queda (las pantallas de 768 px pierden la barra de tareas).
            readonly property int entries: window.market && window.cafe ? 15 : 12
            readonly property int groups: !window.market ? 4 : low ? 2 : 3
            readonly property int itemHeight: Math.max(29, Math.min(low ? (window.market ? 36 : 34) : 38, Math.floor(
                (navFlick.height - groups * (low ? 7 : 24)) / entries)))

            // Franja del area.
            Rectangle {
                width: 5
                height: parent.height
                color: window.areaColor
                visible: window.market && window.working
                z: 2
            }

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: sidebar.low ? (window.market ? 34 : 40) : 55
                    Layout.leftMargin: Theme.sp3
                    Layout.rightMargin: Theme.sp2
                    spacing: Theme.sp2
                    Image {
                        source: window.market ? "qrc:/icons/poscuba-mercado.png" : "qrc:/icons/poscuba.png"
                        Layout.preferredWidth: sidebar.low && window.market ? 26 : 30
                        Layout.preferredHeight: sidebar.low && window.market ? 26 : 30
                        smooth: true
                        mipmap: true
                    }
                    Label {
                        Layout.fillWidth: true
                        text: window.editionName
                        font.pixelSize: Theme.fontMedium
                        font.bold: true
                        fontSizeMode: Text.HorizontalFit
                        minimumPixelSize: 13
                    }
                }

                AreaSelector {
                    visible: window.market && window.working
                    Layout.fillWidth: true
                    Layout.leftMargin: Theme.sp2 + 2
                    Layout.rightMargin: Theme.sp2 - 2
                    Layout.bottomMargin: sidebar.low ? 4 : 0
                    low: sidebar.low
                }

                Flickable {
                    id: navFlick
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    contentHeight: nav.implicitHeight
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar { }

                    ColumnLayout {
                        id: nav
                        x: window.market ? 5 : 0
                        width: navFlick.width - x
                        spacing: 0

                        NavGroup {
                            low: sidebar.low
                            text: !window.market ? qsTr("VENDER") : window.cafe ? qsTr("CAFETERÍA") : qsTr("MERCADO")
                            tone: window.market ? window.areaColor : Theme.section("venta")
                            visible: window.working && (!window.market || !sidebar.low)
                        }

                        SidebarButton {
                            Layout.fillWidth: true
                            implicitHeight: sidebar.itemHeight
                            visible: window.working
                            section: "venta"
                            tone: window.market ? window.areaColor : Theme.section(section)
                            text: qsTr("Venta")
                            tip: qsTr("Cobrar a los clientes: buscar productos, armar el carrito, aplicar descuentos y cobrar en efectivo, transferencia o mixto.")
                            shortcutText: "Ctrl+1"
                            selected: window.shownPage === window.pageSale
                            onClicked: window.go(window.pageSale)
                        }

                        SidebarButton {
                            Layout.fillWidth: true
                            implicitHeight: sidebar.itemHeight
                            visible: window.working && window.cafe
                            section: "pedidos"
                            tone: window.market ? window.areaColor : Theme.section(section)
                            text: qsTr("Pedidos")
                            tip: qsTr("Pedidos por entregar y entregados hoy. El número es cuántos esperan.")
                            shortcutText: "Ctrl+Shift+O"
                            badge: marketCtrl.pendingCount > 0 ? String(marketCtrl.pendingCount) : ""
                            selected: window.shownPage === window.pageOrders
                            onClicked: window.go(window.pageOrders)
                        }

                        SidebarButton {
                            Layout.fillWidth: true
                            implicitHeight: sidebar.itemHeight
                            visible: window.working && window.cafe
                            section: "elaboracion"
                            tone: window.market ? window.areaColor : Theme.section(section)
                            text: qsTr("Raciones")
                            tip: qsTr("Comida preparada: sumar raciones y anotar mermas.")
                            shortcutText: "Ctrl+Shift+E"
                            selected: window.shownPage === window.pageKitchen
                            onClicked: window.go(window.pageKitchen)
                        }

                        SidebarButton {
                            Layout.fillWidth: true
                            implicitHeight: sidebar.itemHeight
                            visible: window.working && window.cafe
                            section: "insumos"
                            tone: window.market ? window.areaColor : Theme.section(section)
                            text: qsTr("Insumos")
                            tip: qsTr("Lo que se usa para elaborar. El número es cuántos insumos quedan en poco.")
                            shortcutText: "Ctrl+Shift+I"
                            badge: supplyCtrl.lowCount > 0 ? String(supplyCtrl.lowCount) : ""
                            badgeTone: Theme.warning
                            selected: window.shownPage === window.pageSupplies
                            onClicked: window.go(window.pageSupplies)
                        }

                        NavGroup { low: sidebar.low; text: qsTr("MERCANCÍA"); section: "productos"; visible: window.admin && !window.market }

                        SidebarButton {
                            Layout.fillWidth: true
                            implicitHeight: sidebar.itemHeight
                            visible: window.admin
                            section: "productos"
                            tone: window.market ? window.areaColor : Theme.section(section)
                            text: window.cafe ? qsTr("Menú") : qsTr("Productos")
                            tip: qsTr("Catálogo: crear y editar productos, precios, costos, códigos, categorías y stock mínimo.")
                            shortcutText: "Ctrl+2"
                            selected: window.shownPage === window.pageProducts
                            onClicked: window.go(window.pageProducts)
                        }

                        SidebarButton {
                            Layout.fillWidth: true
                            implicitHeight: sidebar.itemHeight
                            visible: window.admin
                            section: "inventario"
                            tone: window.market ? window.areaColor : Theme.section(section)
                            text: qsTr("Inventario")
                            tip: qsTr("Entradas de mercancía, ajustes de stock y el historial de movimientos de cada producto. El número es cuántos tienen stock bajo.")
                            shortcutText: "Ctrl+3"
                            badge: inventoryCtrl.lowStockCount > 0 ? String(inventoryCtrl.lowStockCount) : ""
                            badgeTone: Theme.danger
                            selected: window.shownPage === window.pageInventory
                            onClicked: window.go(window.pageInventory)
                        }

                        SidebarButton {
                            Layout.fillWidth: true
                            implicitHeight: sidebar.itemHeight
                            visible: window.admin
                            section: "compras"
                            tone: window.market ? window.areaColor : Theme.section(section)
                            text: qsTr("Compras")
                            tip: qsTr("Compras a proveedores y lo que se les debe. El número es a cuántos proveedores se les debe.")
                            shortcutText: "Ctrl+Shift+P"
                            badge: purchaseCtrl.creditorsCount > 0 ? String(purchaseCtrl.creditorsCount) : ""
                            selected: window.shownPage === window.pagePurchases
                            onClicked: window.go(window.pagePurchases)
                        }

                        NavGroup {
                            low: sidebar.low
                            text: qsTr("NEGOCIO")
                            tone: window.market ? window.neutral : Theme.section("gastos")
                            visible: window.market ? window.working : window.admin
                        }

                        SidebarButton {
                            Layout.fillWidth: true
                            implicitHeight: sidebar.itemHeight
                            visible: window.working
                            section: "caja"
                            tone: window.market ? window.neutral : Theme.section(section)
                            text: qsTr("Caja")
                            tip: qsTr("Abrir y cerrar la caja (arqueo), registrar ingresos y retiros de efectivo y ver los cierres anteriores.")
                            shortcutText: "Ctrl+4"
                            badge: cashCtrl.isOpen ? qsTr("abierta") : qsTr("cerrada")
                            badgeTone: cashCtrl.isOpen ? Theme.success : Theme.danger
                            selected: window.shownPage === window.pageCash
                            onClicked: window.go(window.pageCash)
                        }

                        SidebarButton {
                            Layout.fillWidth: true
                            implicitHeight: sidebar.itemHeight
                            visible: window.working
                            section: "clientes"
                            tone: window.market ? window.neutral : Theme.section(section)
                            text: qsTr("Clientes")
                            tip: qsTr("Clientes que compran a crédito (fiado): cuánto debe cada uno, su historial y los abonos. El número es cuántos deben.")
                            shortcutText: "Ctrl+Shift+C"
                            badge: customerCtrl.debtorsCount > 0 ? String(customerCtrl.debtorsCount) : ""
                            selected: window.shownPage === window.pageCustomers
                            onClicked: window.go(window.pageCustomers)
                        }

                        SidebarButton {
                            Layout.fillWidth: true
                            implicitHeight: sidebar.itemHeight
                            visible: window.admin
                            section: "gastos"
                            tone: window.market ? window.neutral : Theme.section(section)
                            text: qsTr("Gastos")
                            tip: qsTr("Gastos del negocio (alquiler, electricidad, salarios…), gastos fijos mensuales y ganancia neta.")
                            shortcutText: "Ctrl+Shift+G"
                            selected: window.shownPage === window.pageExpenses
                            onClicked: window.go(window.pageExpenses)
                        }

                        SidebarButton {
                            Layout.fillWidth: true
                            implicitHeight: sidebar.itemHeight
                            visible: window.admin
                            section: "reportes"
                            tone: window.market ? window.neutral : Theme.section(section)
                            text: qsTr("Reportes")
                            tip: qsTr("Ventas por día, semana o mes, productos más vendidos, ganancia y exportación a Excel (CSV).")
                            shortcutText: "Ctrl+5"
                            selected: window.shownPage === window.pageReports
                            onClicked: window.go(window.pageReports)
                        }

                        NavGroup { low: sidebar.low; text: qsTr("SISTEMA"); section: "configuracion"; visible: window.admin || !app.dbReady }

                        SidebarButton {
                            Layout.fillWidth: true
                            implicitHeight: sidebar.itemHeight
                            visible: window.admin
                            section: "configuracion"
                            text: qsTr("Configuración")
                            tip: qsTr("Datos del negocio, formato y salida del ticket (PDF o impresora), monedas y tasas de cambio.")
                            shortcutText: "Ctrl+6"
                            selected: window.shownPage === window.pageSettings
                            onClicked: window.go(window.pageSettings)
                        }

                        SidebarButton {
                            Layout.fillWidth: true
                            implicitHeight: sidebar.itemHeight
                            visible: window.admin
                            section: "usuarios"
                            text: qsTr("Usuarios")
                            tip: qsTr("Crear cajeros y administradores, asignar PIN y desactivar usuarios.")
                            shortcutText: "Ctrl+7"
                            selected: window.shownPage === window.pageUsers
                            onClicked: window.go(window.pageUsers)
                        }

                        SidebarButton {
                            Layout.fillWidth: true
                            implicitHeight: sidebar.itemHeight
                            visible: window.admin
                            section: "respaldos"
                            text: qsTr("Respaldos")
                            tip: qsTr("Copias de seguridad de todos los datos: hacerlas, guardarlas en una USB y restaurarlas.")
                            shortcutText: "Ctrl+8"
                            selected: window.shownPage === window.pageBackups
                            onClicked: window.go(window.pageBackups)
                        }

                        SidebarButton {
                            Layout.fillWidth: true
                            implicitHeight: sidebar.itemHeight
                            visible: window.admin || !app.dbReady
                            section: "estado"
                            text: qsTr("Estado")
                            tip: qsTr("Información técnica: ubicación de la base de datos y versiones. Útil si hay que pedir soporte.")
                            shortcutText: "Ctrl+9"
                            selected: window.shownPage === window.pageStatus
                            onClicked: window.go(window.pageStatus)
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 1
                    color: Theme.border
                }

                RowLayout {
                    visible: window.working
                    Layout.fillWidth: true
                    Layout.leftMargin: Theme.sp3
                    Layout.rightMargin: Theme.sp2
                    Layout.topMargin: sidebar.low ? (window.market ? 1 : 2) : Theme.sp2
                    spacing: Theme.sp2
                    Rectangle {
                        Layout.preferredWidth: 30
                        Layout.preferredHeight: 30
                        radius: 15
                        color: Theme.category(app.userName.length)
                        Label {
                            anchors.centerIn: parent
                            text: app.userName.charAt(0).toUpperCase()
                            color: Theme.onSection
                            font.bold: true
                        }
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 0
                        Label { text: app.userName; font.bold: true; elide: Text.ElideRight; Layout.fillWidth: true }
                        Label {
                            text: app.isAdmin ? qsTr("Administrador") : qsTr("Cajero")
                            color: Theme.textMuted
                            font.pixelSize: Theme.fontSmall - 1
                        }
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    Layout.margins: sidebar.low ? (window.market ? 1 : 3) : Theme.sp2
                    spacing: Theme.sp1
                    AppButton {
                        Layout.fillWidth: true
                        visible: window.working
                        kind: "ghost"
                        iconName: "key"
                        focusPolicy: Qt.NoFocus
                        onClicked: changePinDialog.openNew()
                        HelpTip { text: qsTr("Cambiar mi PIN: el PIN con el que entras. Te pedirá el PIN actual.") }
                    }
                    AppButton {
                        Layout.fillWidth: true
                        visible: window.working
                        kind: "ghost"
                        iconName: "logout"
                        focusPolicy: Qt.NoFocus
                        onClicked: window.logout()
                        HelpTip { text: qsTr("Cerrar sesión (Ctrl+L): vuelve a la entrada para que otro usuario use la caja. La caja sigue abierta; el carrito en curso se vacía.") }
                    }
                    AppButton {
                        Layout.fillWidth: true
                        kind: "ghost"
                        iconName: "help"
                        focusPolicy: Qt.NoFocus
                        onClicked: window.openHelp("")
                        HelpTip { text: qsTr("Ayuda (F1): manual de usuario en la sección de la pantalla o ventana que tienes delante.") }
                    }
                    AppButton {
                        Layout.fillWidth: true
                        kind: "ghost"
                        iconName: app.darkTheme ? "sun" : "moon"
                        focusPolicy: Qt.NoFocus
                        onClicked: app.darkTheme = !app.darkTheme
                        HelpTip { text: app.darkTheme ? qsTr("Cambiar al tema claro. Se recuerda al volver a abrir el programa.")
                                                      : qsTr("Cambiar al tema oscuro, más cómodo con poca luz. Se recuerda al volver a abrir el programa.") }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillHeight: true
            Layout.preferredWidth: 1
            color: Theme.border
        }

        // Contenedor: ocultarlo sin sesion evita que las pantallas respondan a sus atajos detras del login.
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: window.working || !app.dbReady

        StackLayout {
            anchors.fill: parent
            currentIndex: window.shownPage

            SaleScreen { }
            ProductsScreen { }
            InventoryScreen { }
            CashScreen { }
            ReportsScreen { }
            SettingsScreen { id: settingsScreen }
            UsersScreen { }
            BackupScreen { }
            StatusScreen { }
            CustomersScreen { }
            ExpensesScreen { }
            PurchasesScreen { }
            OrdersScreen { }
            KitchenScreen { }
            SuppliesScreen { }
        }

        // Borde superior de la pagina con el color del area (neutro en las comunes).
        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            height: 5
            visible: window.market && window.working
            color: window.areaPage ? window.areaColor : Theme.borderStrong
        }
        }
    }

    LoginScreen {
        anchors.fill: parent
        visible: app.dbReady && !app.loggedIn
        onLoggedIn: {
            window.currentPage = window.pageSale
            window.showToast(qsTr("Hola, %1.").arg(app.userName), false)
        }
    }

    HelpDialog { id: helpDialog }

    ChangePinDialog {
        id: changePinDialog
        onDone: window.showToast(qsTr("PIN cambiado."), false)
    }

    Toast { id: toast }
}
