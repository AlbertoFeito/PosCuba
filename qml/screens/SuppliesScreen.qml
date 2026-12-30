import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

// Insumos de la cafeteria: sacar, devolver y traer del mercado; el administrador los crea y edita.
Item {
    id: root

    property var inactive: []
    readonly property bool interactive: visible && !supplyDialog.visible && !inactiveDialog.visible
                                        && !confirmDialog.visible && !suppliesView.busy

    function notify(message, isError) {
        var w = ApplicationWindow.window
        if (w && w.showToast)
            w.showToast(message, isError)
    }

    function setActive(id, on) {
        var r = productCtrl.setActive(id, on)
        notify(r.ok ? (on ? qsTr("Insumo reactivado.") : qsTr("Insumo desactivado.")) : r.error, !r.ok)
        supplyCtrl.refresh()
    }

    onVisibleChanged: if (visible) { supplyCtrl.refresh(); suppliesView.focusList() }

    Shortcut { sequence: "Ctrl+N"; enabled: root.interactive && app.isAdmin; onActivated: supplyDialog.openNew() }
    Shortcut {
        sequence: "F3"
        enabled: root.interactive && app.isAdmin && suppliesView.current !== null
        onActivated: supplyDialog.openEdit(suppliesView.current.id)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.sp4
        spacing: Theme.sp3

        ScreenHeader {
            Layout.fillWidth: true
            section: "insumos"
            areaBound: true
            title: qsTr("Insumos")
            subtitle: qsTr("Lo que se usa para elaborar: no se vende")
            HelpButton { topic: "elaboracion" }
            PrimaryButton {
                tone: Theme.areaColor("cafe")
                iconName: "add"
                visible: app.isAdmin || !app.loggedIn
                text: qsTr("Nuevo insumo")
                focusPolicy: Qt.NoFocus
                onClicked: supplyDialog.openNew()
                HelpTip { text: qsTr("Crea un insumo: pan, arroz, queso… con su propia existencia (Ctrl+N).") }
            }
        }

        SuppliesView {
            id: suppliesView
            Layout.fillWidth: true
            Layout.fillHeight: true
            onEditRequested: supplyDialog.openEdit(supplyId)
            onDeactivateRequested: {
                confirmDialog.supplyId = supplyId
                confirmDialog.supplyName = name
                confirmDialog.open()
            }
            onInactiveRequested: {
                root.inactive = supplyCtrl.inactiveSupplies()
                inactiveDialog.open()
            }
        }
    }

    SupplyDialog {
        id: supplyDialog
        onSaved: {
            root.notify(qsTr("Insumo guardado."), false)
            suppliesView.selectedId = supplyDialog.savedId
        }
        onClosed: suppliesView.focusList()
    }

    AppDialog {
        id: confirmDialog
        section: "insumos"
        property int supplyId: 0
        property string supplyName: ""
        onAboutToShow: help.enter("elaboracion")
        onAboutToHide: help.leave("elaboracion")
        title: qsTr("Desactivar insumo")
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: 440
        onClosed: suppliesView.focusList()

        ColumnLayout {
            anchors.fill: parent
            spacing: Theme.sp3
            Label {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("¿Desactivar «%1»?\nNo se borra: se puede reactivar.").arg(confirmDialog.supplyName)
            }
            RowLayout {
                Layout.alignment: Qt.AlignRight
                AppButton { text: qsTr("Cancelar (Esc)"); onClicked: confirmDialog.close() }
                PrimaryButton {
                    kind: "danger"
                    text: qsTr("Desactivar")
                    onClicked: { confirmDialog.close(); root.setActive(confirmDialog.supplyId, false) }
                }
            }
        }
    }

    AppDialog {
        id: inactiveDialog
        section: "insumos"
        closable: true
        onAboutToShow: help.enter("elaboracion")
        onAboutToHide: help.leave("elaboracion")
        title: qsTr("Insumos desactivados")
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: 460
        height: 420
        onClosed: suppliesView.focusList()

        ListView {
            id: inactiveList
            anchors.fill: parent
            clip: true
            model: root.inactive
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar { }
            delegate: RowLayout {
                width: inactiveList.width
                height: 44
                Label { Layout.fillWidth: true; text: modelData.name; elide: Text.ElideRight }
                AppButton {
                    text: qsTr("Reactivar")
                    onClicked: {
                        root.setActive(modelData.id, true)
                        root.inactive = supplyCtrl.inactiveSupplies()
                    }
                }
            }
            Label {
                anchors.centerIn: parent
                visible: inactiveList.count === 0
                text: qsTr("No hay insumos desactivados.")
                color: Theme.textMuted
            }
        }
    }
}
