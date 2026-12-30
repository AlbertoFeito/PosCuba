import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

// Crear en la otra area el mismo producto: solo hace falta su precio de venta alli.
AppDialog {
    id: dlg
    scanSafe: true

    property int productId: 0
    property string productName: ""
    property string area: "cafe"
    property string errorText: ""
    property string helpTopic: "productos"
    property var createdProduct: ({})
    signal created()

    function openFor(id, name, target) {
        productId = id
        productName = name
        area = target
        priceField.text = ""
        errorText = ""
        open()
    }

    function trySave() {
        var r = purchaseCtrl.createTwin(productId, area, priceField.text)
        if (!r.ok) {
            errorText = r.error
            return
        }
        createdProduct = r.product
        close()
        created()
    }

    section: "productos"
    iconName: area === "cafe" ? "kitchen" : "sale"
    onAboutToShow: help.enter(helpTopic)
    onAboutToHide: help.leave(helpTopic)
    title: qsTr("Crear en %1").arg(Theme.areaName(area))
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: 460
    closePolicy: Popup.CloseOnEscape
    onOpened: priceField.forceActiveFocus()

    ColumnLayout {
        anchors.fill: parent
        spacing: Theme.sp3

        Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            text: qsTr("«%1» tendrá en %2 su propio precio y su propia existencia (empieza en 0).")
                  .arg(dlg.productName).arg(Theme.areaName(dlg.area))
        }
        RowLayout {
            spacing: Theme.sp3
            Label { text: qsTr("Precio de venta en %1 *").arg(Theme.areaName(dlg.area)) }
            AppTextField {
                id: priceField
                tone: Theme.areaColor(dlg.area)
                Layout.preferredWidth: 140
                placeholderText: "0.00"
                inputMethodHints: Qt.ImhFormattedNumbersOnly
                onAccepted: dlg.trySave()
            }
        }
        Label {
            Layout.fillWidth: true
            visible: dlg.errorText !== ""
            text: dlg.errorText
            color: Theme.danger
            wrapMode: Text.Wrap
        }
        RowLayout {
            Layout.alignment: Qt.AlignRight
            spacing: Theme.sp2
            AppButton { text: qsTr("Cancelar (Esc)"); onClicked: dlg.close() }
            PrimaryButton {
                tone: Theme.areaColor(dlg.area)
                iconName: "add"
                text: qsTr("Crear (Enter)")
                onClicked: dlg.trySave()
            }
        }
    }
}
