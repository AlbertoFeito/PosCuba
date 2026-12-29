import QtQuick 2.12
import "../theme"

// Icono PNG en dos tintas (no hay soporte svg).
// onFill: true cuando va sobre un relleno de color (seccion o estado).
// Es un Item: el tamano implicito de una Image seria el del PNG (64) y agrandaria los controles.
Item {
    id: icon
    property string name: ""
    property bool onFill: false
    property int size: 20

    // Tinta oscura en: tema claro sobre fondo normal, o tema oscuro sobre relleno.
    readonly property string ink: Theme.dark === onFill ? "dark" : "light"

    implicitWidth: size
    implicitHeight: size

    Image {
        anchors.fill: parent
        source: icon.name === "" ? "" : "qrc:/icons/" + icon.ink + "/" + icon.name + ".png"
        smooth: true
        mipmap: true
        fillMode: Image.PreserveAspectFit
    }
}
