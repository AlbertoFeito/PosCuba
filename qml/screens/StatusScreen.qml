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
            section: "estado"
            title: qsTr("Estado del sistema")
            subtitle: qsTr("Datos técnicos para pedir soporte")
        }

        Panel {
            Layout.fillWidth: true
            Layout.maximumWidth: 800
            Layout.preferredHeight: info.implicitHeight + 2 * Theme.sp4
            tone: Theme.section("estado")

            GridLayout {
                id: info
                anchors.fill: parent
                anchors.margins: Theme.sp4
                columns: 2
                columnSpacing: Theme.sp4
                rowSpacing: Theme.sp2

                Label { text: qsTr("Base de datos:"); font.bold: true }
                Label {
                    text: app.dbReady ? qsTr("Lista") : qsTr("Error")
                    color: app.dbReady ? Theme.success : Theme.danger
                    font.bold: true
                }
                Label { text: qsTr("Archivo:"); font.bold: true; HelpTip { text: qsTr("Ubicación de la base de datos. No la copies con el programa abierto: usa Respaldos.") } }
                Label { text: app.dbPath; elide: Text.ElideMiddle; Layout.fillWidth: true }
                Label { text: qsTr("Versión del esquema:"); font.bold: true; HelpTip { text: qsTr("Versión de la estructura de datos. Los respaldos de versiones anteriores se actualizan solos al restaurar.") } }
                Label { text: app.schemaVersion }
                Label { text: qsTr("SQLite:"); font.bold: true }
                Label { text: app.sqliteVersion }
                Label { text: qsTr("Qt:"); font.bold: true }
                Label { text: app.qtVersion }
                Label { text: qsTr("Versión:"); font.bold: true }
                Label { text: app.appVersion }
            }
        }

        Label {
            visible: !app.dbReady
            text: app.errorMessage
            color: Theme.danger
            wrapMode: Text.Wrap
            Layout.fillWidth: true
        }
        Item { Layout.fillHeight: true }
    }
}
