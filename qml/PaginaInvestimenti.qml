pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Sezione «Investimenti»: patrimonio, salvadanai e strumenti con valore, versato e rendimento.
Page {
    id: pagina

    required property InvestimentiViewModel investimenti
    required property SalvadanaiViewModel salvadanai
    property bool largo: false

    signal nuovoStrumento()
    signal apriStrumento(var idStrumento)
    signal nuovoSalvadanaio()
    signal apriSalvadanaio(var idSalvadanaio)

    implicitWidth: 360
    implicitHeight: 640

    onVisibleChanged: if (visible) {
        investimenti.aggiorna()
        salvadanai.aggiorna()
    }

    header: ToolBar {
        Material.background: "transparent"
        Material.elevation: 0
        Label {
            anchors.centerIn: parent
            text: qsTr("Investimenti")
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
            width: Math.min(scorrimento.availableWidth - 32, 760)
            spacing: 12

            Label {
                Layout.fillWidth: true
                visible: pagina.investimenti.errori.length > 0
                text: pagina.investimenti.errori
                color: Stile.pericolo
                wrapMode: Text.WordWrap
            }

            // --- Patrimonio -----------------------------------------------------------
            Pane {
                Layout.fillWidth: true
                Layout.topMargin: 8
                padding: 18
                Material.elevation: 0
                Material.roundedScale: Material.ExtraLargeScale
                Material.background: Stile.superficie

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 10

                    Label { text: qsTr("Patrimonio"); color: Stile.testoSecondario; font.pixelSize: 13 }
                    Label { text: pagina.investimenti.patrimonio; font.pixelSize: 32; font.bold: true }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        rowSpacing: 4
                        columnSpacing: 16

                        Label { text: qsTr("Liquidità (conto corrente)"); color: Stile.testoSecondario }
                        Label { Layout.alignment: Qt.AlignRight; text: pagina.investimenti.liquidita; font.bold: true }
                        Label { text: qsTr("Conto investimenti"); color: Stile.testoSecondario }
                        Label { Layout.alignment: Qt.AlignRight; text: pagina.investimenti.contoInvestimenti; font.bold: true; color: Stile.trasferimento }
                        Label {
                            text: qsTr("Strumenti esterni (polizze…)")
                            color: Stile.testoSecondario
                            opacity: pagina.investimenti.includiEsterni ? 1.0 : 0.55
                        }
                        Label {
                            Layout.alignment: Qt.AlignRight
                            text: pagina.investimenti.esterni
                            font.bold: true
                            opacity: pagina.investimenti.includiEsterni ? 1.0 : 0.55
                        }
                    }

                    Switch {
                        text: qsTr("Includi strumenti esterni")
                        checked: pagina.investimenti.includiEsterni
                        onToggled: pagina.investimenti.includiEsterni = checked
                    }
                }
            }

            // --- Salvadanai ----------------------------------------------------------------
            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 8
                Label {
                    Layout.fillWidth: true
                    text: qsTr("Salvadanai")
                    font.bold: true
                    font.pixelSize: 16
                }
                Button {
                    text: qsTr("+ Nuovo salvadanaio")
                    flat: true
                    font.capitalization: Font.MixedCase
                    onClicked: pagina.nuovoSalvadanaio()
                }
            }

            Label {
                Layout.fillWidth: true
                text: pagina.salvadanai.aperti.length === 0
                      ? qsTr("Metti da parte soldi per qualcosa: i soldi restano sul conto, il salvadanaio ricorda che sono impegnati.")
                      : qsTr("Messi da parte in tutto: %1, sempre sul conto corrente.").arg(pagina.salvadanai.accantonato)
                color: Stile.testoSecondario
                wrapMode: Text.WordWrap
            }

            Label {
                Layout.fillWidth: true
                visible: pagina.salvadanai.errori.length > 0
                text: pagina.salvadanai.errori
                color: Stile.pericolo
                wrapMode: Text.WordWrap
            }

            Repeater {
                model: pagina.salvadanai.mostraConclusi ? pagina.salvadanai.aperti.concat(pagina.salvadanai.conclusi)
                                                        : pagina.salvadanai.aperti

                delegate: ItemDelegate {
                    id: salvadanaio
                    required property var modelData
                    Layout.fillWidth: true
                    opacity: modelData.concluso ? 0.6 : 1.0
                    onClicked: pagina.apriSalvadanaio(modelData.idSalvadanaio)
                    padding: 14

                    background: Rectangle {
                        radius: Stile.raggioRiquadro
                        color: salvadanaio.pressed ? Stile.tenue : Stile.superficie
                    }

                    contentItem: RowLayout {
                        spacing: 12
                        IconaCategoria {
                            Layout.alignment: Qt.AlignTop
                            categoria: salvadanaio.modelData.nome
                            colore: salvadanaio.modelData.colore
                            icona: salvadanaio.modelData.icona
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 4
                            RowLayout {
                                Layout.fillWidth: true
                                Label {
                                    Layout.fillWidth: true
                                    text: salvadanaio.modelData.nome
                                    font.pixelSize: 15
                                    font.bold: true
                                    elide: Text.ElideRight
                                }
                                Label {
                                    text: salvadanaio.modelData.obiettivo.length > 0
                                          ? qsTr("%1 di %2").arg(salvadanaio.modelData.accantonato).arg(salvadanaio.modelData.obiettivo)
                                          : salvadanaio.modelData.accantonato
                                    font.bold: true
                                }
                            }
                            Rectangle {
                                Layout.fillWidth: true
                                visible: salvadanaio.modelData.frazione >= 0
                                implicitHeight: 6
                                radius: 3
                                color: Stile.separatore
                                Rectangle {
                                    width: parent.width * Math.max(0, Math.min(1, salvadanaio.modelData.frazione))
                                    height: parent.height
                                    radius: 3
                                    color: salvadanaio.modelData.colore.length > 0 ? salvadanaio.modelData.colore : Stile.accento
                                }
                            }
                            Label {
                                Layout.fillWidth: true
                                text: salvadanaio.modelData.dettaglio
                                color: Stile.testoSecondario
                                font.pixelSize: 12
                                elide: Text.ElideRight
                            }
                        }
                    }
                }
            }

            Switch {
                visible: pagina.salvadanai.conclusi.length > 0
                text: qsTr("Mostra i conclusi (%1)").arg(pagina.salvadanai.conclusi.length)
                checked: pagina.salvadanai.mostraConclusi
                onToggled: pagina.salvadanai.mostraConclusi = checked
            }

            // --- Strumenti -----------------------------------------------------------------
            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 8
                Label {
                    Layout.fillWidth: true
                    text: qsTr("Strumenti")
                    font.bold: true
                    font.pixelSize: 16
                }
                Button {
                    text: qsTr("+ Nuovo strumento")
                    flat: true
                    font.capitalization: Font.MixedCase
                    onClicked: pagina.nuovoStrumento()
                }
            }

            Label {
                Layout.fillWidth: true
                visible: pagina.investimenti.strumenti.length === 0
                text: qsTr("Nessuno strumento. Aggiungi fondi, certificati, polizze o previdenza per seguirne valore, versato e rendimento.")
                color: Stile.testoSecondario
                wrapMode: Text.WordWrap
            }

            Repeater {
                model: pagina.investimenti.strumenti

                delegate: ItemDelegate {
                    id: voce
                    required property var modelData
                    Layout.fillWidth: true
                    opacity: modelData.archiviato ? 0.5 : 1.0
                    onClicked: pagina.apriStrumento(modelData.idStrumento)
                    padding: 16

                    background: Rectangle {
                        radius: Stile.raggioRiquadro
                        color: voce.pressed ? Stile.tenue : Stile.superficie
                    }

                    contentItem: GridLayout {
                        columns: pagina.largo ? 4 : 2
                        columnSpacing: 12
                        rowSpacing: 2

                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.columnSpan: pagina.largo ? 1 : 2
                            spacing: 0
                            Label { Layout.fillWidth: true; text: voce.modelData.nome; font.pixelSize: 15; font.bold: true; elide: Text.ElideRight }
                            Label {
                                Layout.fillWidth: true
                                text: {
                                    const parti = [voce.modelData.tipo, voce.modelData.esterno ? qsTr("esterno") : qsTr("conto investimenti")]
                                    if (voce.modelData.archiviato)
                                        parti.push(qsTr("chiuso"))
                                    else if (voce.modelData.esclusoDalPatrimonio)
                                        parti.push(qsTr("escluso dal patrimonio"))
                                    else if (voce.modelData.ultimaValutazione.length > 0)
                                        parti.push(qsTr("valore al %1").arg(voce.modelData.ultimaValutazione))
                                    return parti.join(" · ")
                                }
                                color: Stile.testoSecondario
                                font.pixelSize: 12
                                elide: Text.ElideRight
                            }
                        }
                        ColumnLayout {
                            spacing: 0
                            Label { text: qsTr("Valore"); color: Stile.testoSecondario; font.pixelSize: 11 }
                            Label { text: voce.modelData.valore; font.bold: true }
                        }
                        ColumnLayout {
                            spacing: 0
                            Label { text: qsTr("Versato"); color: Stile.testoSecondario; font.pixelSize: 11 }
                            Label { text: voce.modelData.versato }
                        }
                        ColumnLayout {
                            Layout.columnSpan: pagina.largo ? 1 : 2
                            spacing: 0
                            Label { text: qsTr("Rendimento"); color: Stile.testoSecondario; font.pixelSize: 11 }
                            Label {
                                text: voce.modelData.rendimento + (voce.modelData.percentuale.length > 0 ? "  (" + voce.modelData.percentuale + ")" : "")
                                font.bold: true
                                color: voce.modelData.segno > 0 ? Stile.entrata : (voce.modelData.segno < 0 ? Stile.uscita : Material.foreground)
                            }
                        }
                    }
                }
            }

            Label {
                Layout.fillWidth: true
                Layout.topMargin: 8
                visible: pagina.investimenti.notaSenzaStrumento.length > 0
                text: pagina.investimenti.notaSenzaStrumento
                color: Stile.avviso
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }

            Item { Layout.preferredHeight: 24 }
        }
    }
}
