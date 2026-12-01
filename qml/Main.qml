import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Finestra di verifica della tappa M1: provvisoria, sarà sostituita dalla home (M4).
ApplicationWindow {
    id: finestra

    required property StatoViewModel stato

    width: 560
    height: 860
    visible: true
    title: qsTr("Bilancio")

    Material.theme: Material.System
    Material.accent: Material.Teal

    ScrollView {
        id: scorrimento
        anchors.fill: parent
        contentWidth: availableWidth

        ColumnLayout {
            width: scorrimento.availableWidth
            spacing: 16

            Item { Layout.preferredHeight: 4 }

            Label {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("Bilancio · verifica della tappa M1")
                font.pixelSize: 22
                font.bold: true
                wrapMode: Text.WordWrap
            }

            Label {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                visible: finestra.stato.erroreAvvio.length > 0
                text: finestra.stato.erroreAvvio
                color: Material.color(Material.Red)
                wrapMode: Text.WordWrap
            }

            // --- Database ------------------------------------------------------
            GroupBox {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                title: qsTr("Database dell'app")

                GridLayout {
                    anchors.fill: parent
                    columns: 2
                    columnSpacing: 12
                    rowSpacing: 6

                    Label { text: qsTr("Percorso"); opacity: 0.7 }
                    Label { Layout.fillWidth: true; text: finestra.stato.percorsoDatabase; wrapMode: Text.WrapAnywhere }

                    Label { text: qsTr("Versione schema"); opacity: 0.7 }
                    Label { Layout.fillWidth: true; text: finestra.stato.versioneSchema }

                    Label { text: qsTr("Dispositivo"); opacity: 0.7 }
                    Label { Layout.fillWidth: true; text: finestra.stato.idDispositivo; wrapMode: Text.WrapAnywhere }

                    Label { text: qsTr("Conti"); opacity: 0.7 }
                    Label { Layout.fillWidth: true; text: finestra.stato.conti; wrapMode: Text.WordWrap }

                    Label { text: qsTr("Categorie"); opacity: 0.7 }
                    Label { Layout.fillWidth: true; text: finestra.stato.riepilogoCategorie; wrapMode: Text.WordWrap }
                }
            }

            // --- Categorie iniziali ----------------------------------------------
            GroupBox {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                title: qsTr("Categorie iniziali")

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 2

                    Repeater {
                        model: finestra.stato.categorie

                        delegate: ColumnLayout {
                            id: voce
                            required property string nome
                            required property string gruppo
                            required property string colore
                            required property string natura
                            required property bool archiviata
                            required property bool primaDelGruppo

                            Layout.fillWidth: true
                            spacing: 2
                            opacity: archiviata ? 0.5 : 1.0

                            RowLayout {
                                visible: voce.primaDelGruppo
                                Layout.topMargin: 8
                                spacing: 8
                                Rectangle { width: 12; height: 12; radius: 6; color: voce.colore }
                                Label {
                                    text: voce.gruppo
                                          + (voce.natura === "entrata" ? qsTr(" · entrate") : "")
                                          + (voce.archiviata ? qsTr(" · archiviato") : "")
                                    font.bold: true
                                }
                            }
                            Label {
                                Layout.leftMargin: 20
                                text: voce.nome
                            }
                        }
                    }
                }
            }

            // --- Prova dei calcoli ---------------------------------------------
            GroupBox {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                title: qsTr("Prova dei calcoli su dati inventati")

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8

                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Crea un database temporaneo in memoria, registra alcuni movimenti inventati e mostra saldi e riepiloghi. Il database dell'app non viene modificato.")
                        wrapMode: Text.WordWrap
                        opacity: 0.8
                    }

                    Button {
                        text: qsTr("Esegui la prova")
                        onClicked: finestra.stato.eseguiProvaCalcoli()
                    }

                    ScrollView {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 520
                        visible: finestra.stato.resocontoProva.length > 0
                        ScrollBar.horizontal.policy: ScrollBar.AsNeeded

                        TextArea {
                            readOnly: true
                            selectByMouse: true
                            wrapMode: TextEdit.NoWrap
                            font.family: Qt.platform.os === "windows" ? "Consolas" : "monospace"
                            font.pixelSize: 12
                            text: finestra.stato.resocontoProva
                        }
                    }
                }
            }

            Item { Layout.preferredHeight: 16 }
        }
    }
}
