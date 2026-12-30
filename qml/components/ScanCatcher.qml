import QtQuick 2.12

// Recoge lo que se teclea (o escanea) mientras el foco esta en una lista de resultados, para
// devolverlo al buscador (target) reemplazando su texto. Uso, dentro de la lista:
//     Keys.forwardTo: [catcher]
//     ScanCatcher { id: catcher; target: campo }
// Se hace con Keys.forwardTo y no con Keys.onPressed para no depender del parametro "event"
// (desaconsejado en Qt 6 y sin sintaxis alternativa en Qt 5.14). Debe quedar "visible" para
// recibir teclas, por eso se oculta con opacity. Flechas y Enter siguen de largo hasta la lista.
TextInput {
    id: catcher
    property Item target: null
    signal typed()      // el buscador ya tiene el primer caracter

    width: 0
    height: 0
    opacity: 0
    activeFocusOnPress: false
    onTextChanged: {
        if (text === "" || target === null)
            return
        var t = text
        text = ""
        target.forceActiveFocus()
        target.text = t
        catcher.typed()
    }
}
