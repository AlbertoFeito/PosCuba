import QtQuick 2.12
import QtQuick.Controls 2.12
import "../theme"

TabBar {
    id: control
    property color tone: Theme.accent
    spacing: Theme.sp1
    padding: 0
    background: Item {
        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.border }
    }
}
