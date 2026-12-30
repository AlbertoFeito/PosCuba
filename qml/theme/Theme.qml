pragma Singleton
import QtQuick 2.12

QtObject {
    id: theme
    property bool dark: true

    // Fondos en tres niveles (azul gris), bordes y texto
    readonly property color bg: dark ? "#0e121a" : "#eef1f6"
    readonly property color surface: dark ? "#171d28" : "#ffffff"
    readonly property color surfaceAlt: dark ? "#1d2533" : "#f5f7fa"
    readonly property color raised: dark ? "#273144" : "#e9edf3"
    readonly property color field: dark ? "#111722" : "#ffffff"
    readonly property color sidebar: dark ? "#111621" : "#e4e8f0"
    readonly property color text: dark ? "#eef2f7" : "#1b222c"
    readonly property color textMuted: dark ? "#a3b1c6" : "#4f5a69"
    readonly property color border: dark ? "#2e3a4f" : "#d3d9e3"
    readonly property color borderStrong: dark ? "#43546f" : "#aab4c3"
    readonly property color accent: dark ? "#60a5fa" : "#1d5fd1"
    // Texto sobre rellenos de color (acento, seccion o estado)
    readonly property color onSection: dark ? "#10141c" : "#ffffff"
    readonly property color accentText: onSection
    readonly property color selection: dark ? "#2b4069" : "#d3e2fb"
    readonly property color overlay: dark ? "#b0060910" : "#80202835"

    // Colores de estado: solo con significado y siempre acompanados de texto o icono
    readonly property color danger: dark ? "#ff6b6b" : "#c62828"
    readonly property color success: dark ? "#4ade80" : "#1f7a34"
    readonly property color warning: dark ? "#facc15" : "#96500a"
    readonly property color info: dark ? "#38bdf8" : "#0369a1"

    // Escala Fibonacci y proporcion aurea
    readonly property real phi: 1.618
    readonly property int sp1: 5
    readonly property int sp2: 8
    readonly property int sp3: 13
    readonly property int sp4: 21
    readonly property int sp5: 34
    readonly property int sp6: 55
    function major(w) { return Math.round(w * 0.618) }
    function minor(w) { return w - major(w) }

    readonly property int fontSize: 15
    readonly property int fontSmall: 13
    readonly property int fontMedium: 18
    readonly property int fontLarge: 24
    readonly property int fontTotal: 39
    readonly property int rowHeight: 40
    readonly property int controlHeight: 38
    readonly property int spacing: sp3
    readonly property int radiusSmall: 5
    readonly property int radius: 8
    readonly property int radiusLarge: 13

    // Ventana estrecha (monitores de 1024 a 1279 px): menu y columnas mas angostos para que nada quede cortado.
    // main.qml la enlaza al ancho de la ventana.
    property bool compact: false
    function col(w) { return compact ? Math.floor(w * 0.85) : w }

    // Color de cada seccion: [tema oscuro, tema claro]
    readonly property var sectionColors: ({
        "venta": ["#34d399", "#0b7a4b"],
        "pedidos": ["#fb923c", "#b4500a"],
        "elaboracion": ["#ff7b72", "#c2333d"],
        "productos": ["#60a5fa", "#1d5fd1"],
        "inventario": ["#22d3ee", "#0b7285"],
        "compras": ["#c084fc", "#7e22ce"],
        "caja": ["#fbbf24", "#8a6100"],
        "clientes": ["#f472b6", "#b4236b"],
        "gastos": ["#d99873", "#9a4a28"],
        "reportes": ["#939bfb", "#4338ca"],
        "configuracion": ["#98accb", "#475872"],
        "usuarios": ["#5eead4", "#0f766e"],
        "respaldos": ["#a3e635", "#47700d"],
        "estado": ["#c3c9d4", "#55606e"],
        "ayuda": ["#7dd3fc", "#0369a1"],
        // Insumos de elaboracion (distinto de la comida que se vende)
        "insumos": ["#d8b36a", "#7a5710"]
    })
    readonly property var sectionIcons: ({
        "venta": "sale", "pedidos": "orders", "elaboracion": "kitchen", "productos": "products",
        "inventario": "inventory", "compras": "purchases", "caja": "cash", "clientes": "customers",
        "gastos": "expenses", "reportes": "reports", "configuracion": "settings", "usuarios": "users",
        "respaldos": "backups", "estado": "status", "ayuda": "help", "insumos": "container"
    })

    // PosCuba Mercado: las pantallas de un area toman su color (main.qml enlaza areas y area).
    property bool areas: false
    property string area: "market"
    readonly property var areaKeys: ({ "venta": true, "pedidos": true, "productos": true,
                                       "inventario": true, "compras": true })
    function areaColor(a) {
        var c = sectionColors[a === "cafe" ? "elaboracion" : "venta"]
        return Qt.darker(c[dark ? 0 : 1], 1.0)
    }
    function areaName(a) { return a === "cafe" ? qsTr("Cafetería") : qsTr("Mercado") }

    function section(key) {
        if (areas && areaKeys[key] === true)
            return areaColor(area)
        var c = sectionColors[key]
        return c ? Qt.darker(c[dark ? 0 : 1], 1.0) : accent
    }
    function sectionIcon(key) { return sectionIcons[key] || "info" }
    function mix(a, b, t) {
        return Qt.rgba(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, 1)
    }
    function tint(c, amount) { return mix(surface, c, amount) }
    function sectionSoft(key) { return tint(section(key), dark ? 0.16 : 0.14) }

    // Fila elegida: en oscuro toma el tono de la seccion
    function selected(key) { return dark ? tint(section(key), 0.30) : selection }

    // Categorias de productos y avatares
    readonly property var categoryPalette: dark
        ? ["#60a5fa", "#34d399", "#fbbf24", "#f472b6", "#c084fc", "#22d3ee", "#fb923c", "#a3e635"]
        : ["#1d5fd1", "#0b7a4b", "#8a6100", "#b4236b", "#7e22ce", "#0b7285", "#b4500a", "#47700d"]
    function category(i) {
        var n = categoryPalette.length
        return Qt.darker(categoryPalette[((i % n) + n) % n], 1.0)
    }
}
