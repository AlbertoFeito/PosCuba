import QtQuick 2.12
import QtQuick.Controls 2.12
import "../theme"

// Aviso breve en la parte inferior. Uso: toast.show("Guardado", false)
Popup {
    id: toast
    property bool isError: false
    property alias text: label.text

    function show(message, error) {
        label.text = message
        isError = error === true
        open()
        timer.restart()
    }

    x: (parent.width - width) / 2
    y: parent.height - height - 32
    padding: 14
    closePolicy: Popup.CloseOnPressOutside
    focus: false

    background: Rectangle {
        radius: Theme.radius
        color: toast.isError ? Theme.danger : Theme.success
    }
    contentItem: Row {
        spacing: Theme.sp2
        AppIcon {
            anchors.verticalCenter: parent.verticalCenter
            name: toast.isError ? "alert" : "check"
            onFill: true
        }
        Label {
            id: label
            anchors.verticalCenter: parent.verticalCenter
            color: Theme.onSection
            font.pixelSize: Theme.fontSize
            font.bold: true
        }
    }

    Timer {
        id: timer
        interval: toast.isError ? 4500 : 2500
        onTriggered: toast.close()
    }
}
