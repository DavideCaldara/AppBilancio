pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Sezione «Ricorrenti»: scadenze da confermare ed elenco delle regole.
Page {
    id: pagina

    required property RicorrentiViewModel ricorrenti
    property bool largo: false

    signal nuovaRegola()
    signal apriRegola(var idRegola)

    implicitWidth: 360
    implicitHeight: 640

    onVisibleChanged: if (visible) ricorrenti.aggiorna()

    header: ToolBar {
        Material.background: "transparent"
        Material.elevation: 0
        Label {
            anchors.centerIn: parent
            text: qsTr("Spese ricorrenti")
            font.pixelSize: 18
            font.bold: true
        }
    }

    ScrollView {
        id: scorrimento
        anchors.fill: parent
        contentWidth: availableWidth

        ColumnLayout {
            x: (scorrimento.availableWidth - width) / 2
            width: Math.min(scorrimento.availableWidth - 32, 720)
            spacing: 10

            Label {
                Layout.fillWidth: true
                visible: pagina.ricorrenti.errori.length > 0
                text: pagina.ricorrenti.errori
                color: Stile.pericolo
                wrapMode: Text.WordWrap
            }

            // --- Da confermare --------------------------------------------------------
            Label {
                visible: pagina.ricorrenti.daConfermare.length > 0
                Layout.topMargin: 8
                text: qsTr("Da confermare")
                font.bold: true
                font.pixelSize: 16
            }

            Repeater {
                model: pagina.ricorrenti.daConfermare

                delegate: Pane {
                    id: scadenza
                    required property var modelData
                    Layout.fillWidth: true
                    padding: 12
                    Material.elevation: 0
                    Material.roundedScale: Material.LargeScale
                    Material.background: Stile.superficie

                    RowLayout {
                        anchors.fill: parent
                        spacing: 8
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 0
                            Label { Layout.fillWidth: true; text: scadenza.modelData.nome; font.bold: true; elide: Text.ElideRight }
                            Label {
                                Layout.fillWidth: true
                                text: scadenza.modelData.data + " · " + scadenza.modelData.importo
                                color: Stile.testoSecondario
                                font.pixelSize: 12
                                elide: Text.ElideRight
                            }
                        }
                        Button {
                            text: qsTr("Salta")
                            flat: true
                            font.capitalization: Font.MixedCase
                            onClicked: pagina.ricorrenti.salta(scadenza.modelData.idOccorrenza)
                        }
                        Button {
                            text: qsTr("Registra")
                            highlighted: true
                            font.capitalization: Font.MixedCase
                            onClicked: pagina.ricorrenti.conferma(scadenza.modelData.idOccorrenza)
                        }
                    }
                }
            }

            // --- Regole -------------------------------------------------------------------
            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 8
                Label {
                    Layout.fillWidth: true
                    text: qsTr("Regole")
                    font.bold: true
                    font.pixelSize: 16
                }
                Button {
                    text: qsTr("+ Nuova regola")
                    flat: true
                    font.capitalization: Font.MixedCase
                    onClicked: pagina.nuovaRegola()
                }
            }

            Label {
                Layout.fillWidth: true
                visible: pagina.ricorrenti.regole.length === 0
                text: qsTr("Nessuna regola. Crea una regola per registrare in automatico spese fisse come telefono, abbonamenti o versamenti mensili, oppure apri un movimento e scegli «Rendi ricorrente».")
                color: Stile.testoSecondario
                wrapMode: Text.WordWrap
            }

            Repeater {
                model: pagina.ricorrenti.regole

                delegate: ItemDelegate {
                    id: regola
                    required property var modelData
                    Layout.fillWidth: true
                    opacity: modelData.attiva && !modelData.terminata ? 1.0 : 0.55
                    onClicked: pagina.apriRegola(modelData.idRegola)
                    padding: 14

                    background: Rectangle {
                        radius: Stile.raggioRiquadro
                        color: regola.pressed ? Stile.tenue : Stile.superficie
                    }

                    contentItem: RowLayout {
                        spacing: 12
                        IconaCategoria {
                            tipo: regola.modelData.tipo
                            categoria: regola.modelData.categoria
                            colore: regola.modelData.colore
                            icona: regola.modelData.icona ?? ""
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 0
                            Label { Layout.fillWidth: true; text: regola.modelData.nome; font.pixelSize: 15; elide: Text.ElideRight }
                            Label {
                                Layout.fillWidth: true
                                text: {
                                    const parti = [regola.modelData.frequenza]
                                    if (regola.modelData.categoria.length > 0)
                                        parti.push(regola.modelData.categoria)
                                    return parti.join(" · ")
                                }
                                color: Stile.testoSecondario
                                font.pixelSize: 12
                                elide: Text.ElideRight
                            }
                            Label {
                                Layout.fillWidth: true
                                text: !regola.modelData.attiva ? qsTr("in pausa")
                                     : regola.modelData.terminata ? qsTr("terminata")
                                     : qsTr("prossima: %1").arg(regola.modelData.prossima)
                                       + (regola.modelData.conferma ? qsTr(" · da confermare") : "")
                                color: Stile.testoSecondario
                                font.pixelSize: 12
                                elide: Text.ElideRight
                            }
                        }
                        Label {
                            text: regola.modelData.importo
                            font.bold: true
                            color: Stile.coloreImporto(regola.modelData.tipo, regola.modelData.tipo === "entrata" ? 1 : -1)
                        }
                    }
                }
            }

            Item { Layout.preferredHeight: 24 }
        }
    }
}
