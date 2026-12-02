pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Novità delle versioni: si apre da sola dopo un aggiornamento e dalle impostazioni.
Page {
    id: pagina

    required property NovitaViewModel novita
    property bool largo: false
    // Aperta all'avvio dopo un aggiornamento: «Ho capito» in fondo.
    property bool allAvvio: false

    signal chiudi()

    // La versione si segna come vista appena la pagina compare: anche il tasto
    // indietro basta a non riproporla.
    Component.onCompleted: if (allAvvio) novita.segnaVista()

    header: ToolBar {
        Material.background: "transparent"
        Material.elevation: 0

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 4
            anchors.rightMargin: 8
            ToolButton {
                text: "←"
                font.pixelSize: 22
                onClicked: pagina.chiudi()
            }
            Label {
                Layout.fillWidth: true
                text: pagina.allAvvio ? qsTr("Novità della versione %1").arg(pagina.novita.versione) : qsTr("Novità e versioni")
                font.pixelSize: 18
                font.bold: true
                elide: Text.ElideRight
            }
        }
    }

    ScrollView {
        id: scorrimento
        anchors.fill: parent
        contentWidth: availableWidth

        ColumnLayout {
            x: (scorrimento.availableWidth - width) / 2
            width: Math.min(scorrimento.availableWidth - 32, 720)
            spacing: 16

            Item { Layout.preferredHeight: 4 }

            Repeater {
                model: pagina.novita.versioni

                delegate: Rectangle {
                    id: riquadro
                    required property var modelData
                    required property int index

                    Layout.fillWidth: true
                    implicitHeight: contenuto.implicitHeight + 36
                    radius: Stile.raggioRiquadro
                    color: Stile.superficie

                    ColumnLayout {
                        id: contenuto
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.margins: 18
                        spacing: 14

                        ColumnLayout {
                            spacing: 2
                            RowLayout {
                                spacing: 8
                                Label {
                                    text: qsTr("Versione %1").arg(riquadro.modelData.versione)
                                    font.pixelSize: 13
                                    font.bold: true
                                    color: Stile.accento
                                }
                                Rectangle {
                                    visible: riquadro.modelData.attuale
                                    implicitWidth: etichettaAttuale.implicitWidth + 16
                                    implicitHeight: 22
                                    radius: 11
                                    color: Stile.accentoTenue
                                    Label {
                                        id: etichettaAttuale
                                        anchors.centerIn: parent
                                        text: qsTr("installata")
                                        font.pixelSize: 11
                                        color: Stile.accento
                                    }
                                }
                                Label {
                                    text: riquadro.modelData.data
                                    font.pixelSize: 13
                                    color: Stile.testoSecondario
                                }
                            }
                            Label {
                                Layout.fillWidth: true
                                text: riquadro.modelData.titolo
                                font.pixelSize: 20
                                font.bold: true
                                wrapMode: Text.WordWrap
                            }
                        }

                        Repeater {
                            model: riquadro.modelData.novita
                            delegate: RowLayout {
                                id: voce
                                required property var modelData
                                Layout.fillWidth: true
                                spacing: 14
                                Rectangle {
                                    Layout.alignment: Qt.AlignTop
                                    implicitWidth: 40
                                    implicitHeight: 40
                                    radius: 20
                                    color: Stile.accentoTenue
                                    Icona {
                                        anchors.centerIn: parent
                                        width: 21
                                        height: 21
                                        nome: voce.modelData.icona ?? ""
                                        colore: Stile.accento
                                    }
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 2
                                    Label {
                                        Layout.fillWidth: true
                                        text: voce.modelData.titolo
                                        font.pixelSize: 15
                                        font.bold: true
                                        wrapMode: Text.WordWrap
                                    }
                                    Label {
                                        Layout.fillWidth: true
                                        text: voce.modelData.testo
                                        color: Stile.testoSecondario
                                        wrapMode: Text.WordWrap
                                    }
                                }
                            }
                        }
                    }
                }
            }

            Button {
                visible: pagina.allAvvio
                Layout.fillWidth: true
                Layout.bottomMargin: 24
                text: qsTr("Ho capito")
                highlighted: true
                onClicked: pagina.chiudi()
            }

            Item { Layout.preferredHeight: 16 }
        }
    }
}
