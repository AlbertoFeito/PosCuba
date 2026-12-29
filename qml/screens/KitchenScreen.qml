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
            section: "elaboracion"
            title: qsTr("Elaboración")
            subtitle: qsTr("Raciones preparadas y mermas")
            HelpButton { topic: "elaboracion" }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            EmptyState {
                anchors.centerIn: parent
                iconName: Theme.sectionIcon("elaboracion")
                title: qsTr("Nada que mostrar todavía.")
                hint: qsTr("Aquí se suman las raciones que se preparan.")
            }
        }
    }
}
