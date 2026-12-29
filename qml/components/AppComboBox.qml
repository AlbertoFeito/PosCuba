import QtQuick 2.12
import QtQuick.Controls 2.12
import "../theme"

ComboBox {
    id: control
    property color tone: Theme.accent

    leftPadding: Theme.sp3
    rightPadding: Theme.sp5
    opacity: enabled ? 1.0 : 0.5

    contentItem: Label {
        text: control.displayText
        font: control.font
        color: Theme.text
        elide: Text.ElideRight
        verticalAlignment: Text.AlignVCenter
    }

    indicator: AppIcon {
        x: control.width - width - Theme.sp2
        y: Math.round((control.height - height) / 2)
        name: "down"
        size: 18
    }

    background: FieldBackground {
        focused: control.activeFocus || control.popup.visible
        hovered: control.hovered
        tone: control.tone
    }

    delegate: ItemDelegate {
        id: option
        width: control.popup.width - 2
        height: Theme.controlHeight
        highlighted: control.highlightedIndex === index
        contentItem: Label {
            // Sirve para listas de textos, arreglos de objetos y modelos de C++.
            text: {
                var role = control.textRole
                if (!role)
                    return modelData
                if (typeof modelData !== "undefined" && modelData !== null && modelData[role] !== undefined)
                    return modelData[role]
                return model[role]
            }
            color: Theme.text
            font.bold: control.currentIndex === index
            elide: Text.ElideRight
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle {
            color: option.highlighted ? Theme.selection : "transparent"
            Rectangle { width: 3; height: parent.height; color: control.tone; visible: control.currentIndex === index }
        }
    }

    popup: Popup {
        y: control.height + 2
        width: Math.max(control.width, 160)
        implicitHeight: Math.min(contentItem.implicitHeight + 2, 306)
        padding: 1
        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: control.popup.visible ? control.delegateModel : null
            currentIndex: control.highlightedIndex
            highlightMoveDuration: 0
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar { }
        }
        background: Rectangle {
            color: Theme.surfaceAlt
            border.color: control.tone
            radius: Theme.radiusSmall
        }
    }
}
