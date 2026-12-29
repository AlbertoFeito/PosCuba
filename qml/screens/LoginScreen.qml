import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

// Inicio de sesion con PIN. En el primer inicio pide crear el PIN del administrador.
Rectangle {
    id: root
    color: Theme.bg

    property int selectedIndex: 0
    property string errorText: ""
    readonly property var users: app.loginUsers
    readonly property var selectedUser: users.length > 0 ? users[Math.min(selectedIndex, users.length - 1)] : ({})

    signal loggedIn()

    function reset() {
        pinField.text = ""
        setupPin.text = ""
        setupConfirm.text = ""
        errorText = ""
        if (selectedIndex >= users.length)
            selectedIndex = 0
        focusInput()
    }

    function focusInput() {
        if (app.needsSetup)
            setupPin.forceActiveFocus()
        else
            pinField.forceActiveFocus()
    }

    function selectUser(i) {
        selectedIndex = i
        pinField.text = ""
        errorText = ""
        pinField.forceActiveFocus()
    }

    function tryLogin() {
        if (!selectedUser.id)
            return
        var r = app.login(selectedUser.id, pinField.text)
        pinField.text = ""
        if (r.ok) {
            errorText = ""
            loggedIn()
        } else {
            errorText = r.error
        }
    }

    function trySetup() {
        var r = app.setupAdmin(setupPin.text, setupConfirm.text)
        if (r.ok) {
            reset()
            loggedIn()
        } else {
            errorText = r.error
        }
    }

    function typeDigit(d) {
        if (pinField.text.length < 8)
            pinField.text += d
        pinField.forceActiveFocus()
    }

    // Diferido: al cerrar sesion se ocultan las pantallas despues y se llevarian el foco.
    onVisibleChanged: if (visible) { reset(); Qt.callLater(focusInput) }
    Component.onCompleted: reset()

    // Bloquea los clics hacia la ventana de abajo
    MouseArea { anchors.fill: parent }

    Panel {
        anchors.centerIn: parent
        width: card.width + 2 * Theme.sp5
        height: card.height + 2 * Theme.sp3
        radius: Theme.radiusLarge
        tone: Theme.section("venta")
    }

    ColumnLayout {
        id: card
        anchors.centerIn: parent
        width: Math.min(560, parent.width - 120)
        spacing: Theme.sp3

        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: Theme.sp3
            Image {
                source: app.marketEdition === true ? "qrc:/icons/poscuba-mercado.png" : "qrc:/icons/poscuba.png"
                Layout.preferredWidth: 44
                Layout.preferredHeight: 44
                smooth: true
                mipmap: true
            }
            Label {
                text: app.editionName ? app.editionName : qsTr("PosCuba")
                font.pixelSize: Theme.fontTotal
                font.bold: true
            }
        }

        // ---------- Primer inicio ----------
        ColumnLayout {
            visible: app.needsSetup
            Layout.fillWidth: true
            spacing: 12

            // Ancho fijo: un Label con ajuste de linea y fillWidth reordena en bucle en Qt 5.
            Label {
                Layout.preferredWidth: 440
                Layout.alignment: Qt.AlignHCenter
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                text: qsTr("Configuración inicial: crea el PIN de «%1». Lo usarás para entrar y para administrar productos, usuarios y reportes.")
                      .arg(app.setupUserName)
                color: Theme.textMuted
            }
            AppTextField {
                tone: Theme.section("venta")
                id: setupPin
                Layout.fillWidth: true
                font.pixelSize: 22
                horizontalAlignment: Text.AlignHCenter
                echoMode: TextInput.Password
                maximumLength: 8
                inputMethodHints: Qt.ImhDigitsOnly
                placeholderText: qsTr("PIN nuevo (4 a 8 dígitos)")
                onAccepted: setupConfirm.forceActiveFocus()
                HelpTip { text: qsTr("PIN del administrador: de 4 a 8 dígitos, solo números. Anótalo en un lugar seguro.") }
            }
            AppTextField {
                tone: Theme.section("venta")
                id: setupConfirm
                Layout.fillWidth: true
                font.pixelSize: 22
                horizontalAlignment: Text.AlignHCenter
                echoMode: TextInput.Password
                maximumLength: 8
                inputMethodHints: Qt.ImhDigitsOnly
                placeholderText: qsTr("Repite el PIN")
                onAccepted: root.trySetup()
            }
            PrimaryButton {
                tone: Theme.section("venta")
                iconName: "save"
                Layout.fillWidth: true
                implicitHeight: 48
                text: qsTr("Guardar PIN y entrar")
                onClicked: root.trySetup()
            }
        }

        // ---------- Inicio de sesion ----------
        ColumnLayout {
            visible: !app.needsSetup
            Layout.alignment: Qt.AlignHCenter
            spacing: 14

            Label {
                Layout.alignment: Qt.AlignHCenter
                text: qsTr("¿Quién eres?")
                color: Theme.textMuted
            }

            // GridLayout (no Flow): un Flow dentro de un ColumnLayout reordena en bucle en Qt 5.
            GridLayout {
                Layout.alignment: Qt.AlignHCenter
                columns: Math.max(1, Math.min(3, root.users.length))
                rowSpacing: 10
                columnSpacing: 10
                Repeater {
                    model: root.users
                    delegate: Rectangle {
                        readonly property bool chosen: index === root.selectedIndex
                        readonly property color tone: Theme.category(index)
                        Layout.preferredWidth: 170
                        Layout.preferredHeight: 55
                        radius: Theme.radius
                        color: chosen ? Theme.tint(tone, 0.22) : Theme.surfaceAlt
                        border.color: chosen ? tone : Theme.border
                        border.width: chosen ? 2 : 1
                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: Theme.sp2
                            anchors.rightMargin: Theme.sp2
                            spacing: Theme.sp2
                            Rectangle {
                                Layout.preferredWidth: 34
                                Layout.preferredHeight: 34
                                radius: 17
                                color: tone
                                Label {
                                    anchors.centerIn: parent
                                    text: String(modelData.name).charAt(0).toUpperCase()
                                    color: Theme.onSection
                                    font.pixelSize: Theme.fontMedium
                                    font.bold: true
                                }
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 0
                                Label {
                                    Layout.fillWidth: true
                                    text: modelData.name
                                    font.bold: true
                                    elide: Text.ElideRight
                                }
                                Label {
                                    Layout.fillWidth: true
                                    text: modelData.hasPin ? modelData.roleText : qsTr("sin PIN")
                                    color: modelData.hasPin ? Theme.textMuted : Theme.warning
                                    font.pixelSize: Theme.fontSmall
                                    elide: Text.ElideRight
                                }
                            }
                        }
                        MouseArea { anchors.fill: parent; onClicked: root.selectUser(index) }
                    }
                }
            }

            AppTextField {
                tone: Theme.section("venta")
                id: pinField
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: 260
                font.pixelSize: 26
                horizontalAlignment: Text.AlignHCenter
                echoMode: TextInput.Password
                maximumLength: 8
                inputMethodHints: Qt.ImhDigitsOnly
                placeholderText: qsTr("PIN de %1").arg(root.selectedUser.name || "")
                onAccepted: root.tryLogin()
                // ← → cambian de usuario sin usar el raton
                Keys.onLeftPressed: root.selectUser((root.selectedIndex + root.users.length - 1) % Math.max(1, root.users.length))
                Keys.onRightPressed: root.selectUser((root.selectedIndex + 1) % Math.max(1, root.users.length))
                HelpTip { text: qsTr("Escribe tu PIN y pulsa Enter. Tras 5 errores seguidos hay que esperar 30 segundos.") }
            }

            // Teclado numerico en pantalla
            GridLayout {
                Layout.alignment: Qt.AlignHCenter
                columns: 3
                rowSpacing: 8
                columnSpacing: 8
                Repeater {
                    model: ["1", "2", "3", "4", "5", "6", "7", "8", "9", "⌫", "0", "OK"]
                    delegate: AppButton {
                        tone: Theme.section("venta")
                        Layout.preferredWidth: 80
                        Layout.preferredHeight: 44
                        text: modelData
                        font.pixelSize: 20
                        focusPolicy: Qt.NoFocus
                        kind: modelData === "OK" ? "primary" : "secondary"
                        onClicked: {
                            if (modelData === "OK")
                                root.tryLogin()
                            else if (modelData === "⌫")
                                pinField.text = pinField.text.slice(0, -1)
                            else
                                root.typeDigit(modelData)
                        }
                    }
                }
            }

            Label {
                Layout.alignment: Qt.AlignHCenter
                text: qsTr("← → cambiar de usuario · Enter entrar")
                color: Theme.textMuted
                font.pixelSize: Theme.fontSmall
            }
        }

        Label {
            Layout.preferredWidth: 440
            Layout.alignment: Qt.AlignHCenter
            horizontalAlignment: Text.AlignHCenter
            visible: root.errorText !== ""
            text: root.errorText
            color: Theme.danger
            wrapMode: Text.Wrap
            font.bold: true
        }
    }

    AppButton {
        tone: Theme.section("venta")
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.margins: 12
        text: qsTr("Ayuda (F1)")
        focusPolicy: Qt.NoFocus
        onClicked: {
            var w = ApplicationWindow.window
            if (w && w.openHelp)
                w.openHelp("")
        }
    }

    Label {
        anchors.bottom: parent.bottom
        anchors.right: parent.right
        anchors.margins: 12
        text: qsTr("Versión %1").arg(app.appVersion)
        color: Theme.textMuted
        font.pixelSize: Theme.fontSmall
    }
}
