pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Sezione «Investimenti»: patrimonio e strumenti con valore, versato e rendimento.
Page {
    id: pagina

    required property InvestimentiViewModel investimenti
    property bool largo: false

    signal nuovoStrumento()
    signal apriStrumento(var idStrumento)

    implicitWidth: 360
    implicitHeight: 640

    onVisibleChanged: if (visible) investimenti.aggiorna()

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
