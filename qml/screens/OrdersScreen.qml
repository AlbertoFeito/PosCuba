import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

Item {
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.sp4
        spacing: Theme.sp3

        ScreenHeader {
            Layout.fillWidth: true
            section: "pedidos"
            title: qsTr("Pedidos")
            subtitle: qsTr("Lo que se cobró y falta por entregar")
            HelpButton { topic: "pedidos" }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            EmptyState {
                anchors.centerIn: parent
                iconName: Theme.sectionIcon("pedidos")
                title: qsTr("No hay pedidos pendientes.")
                hint: qsTr("Aquí aparecen los pedidos con productos de elaboración.")
            }
        }
    }
}
