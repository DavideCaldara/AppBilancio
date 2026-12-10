pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Riconciliazione: confronta il saldo calcolato con quello reale della banca.
Page {
    id: pagina

    required property RiconciliazioneViewModel riconciliazione
    property bool largo: false

    signal chiudi()

    readonly property bool tastieraDiSistema: Qt.platform.os !== "android" && Qt.platform.os !== "ios"

    header: ToolBar {
        Material.background: "transparent"
        Material.elevation: 0

        RowLayout {
            anchors.fill: parent
            ToolButton {
                text: "←"
                font.pixelSize: 22
                onClicked: pagina.chiudi()
            }
            Label {
                Layout.fillWidth: true
                text: qsTr("Riconciliazione con la banca")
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
            width: Math.min(scorrimento.availableWidth - 32, 560)
            spacing: 12

            Label {
                Layout.fillWidth: true
                Layout.topMargin: 8
                text: qsTr("Apri l'app della banca e scrivi il saldo del conto corrente a una data: l'app lo confronta con il saldo che ha calcolato dai movimenti.")
                color: Stile.testoSecondario
                wrapMode: Text.WordWrap
            }

            // --- Data ---------------------------------------------------------------
            RowLayout {
                Layout.fillWidth: true
                spacing: 4
                Label { text: qsTr("Data"); color: Stile.testoSecondario }
                Button {
                    Layout.fillWidth: true
                    flat: true
                    text: pagina.riconciliazione.dataTesto
                    font.capitalization: Font.MixedCase
                    onClicked: {
                        dialogoData.dataIso = pagina.riconciliazione.dataIso
                        dialogoData.open()
                    }
                }
                ToolButton { text: "− 1"; onClicked: pagina.riconciliazione.spostaData(-1) }
                ToolButton { text: "+ 1"; onClicked: pagina.riconciliazione.spostaData(1) }
            }

            // --- Saldo reale ---------------------------------------------------------
            Label { text: qsTr("Saldo nell'app della banca"); color: Stile.testoSecondario; font.pixelSize: 13 }
            RowLayout {
                Layout.fillWidth: true
                // Il saldo della banca può essere negativo: il tastierino non ha il meno.
                ToolButton {
                    visible: !pagina.tastieraDiSistema
                    text: "±"
                    font.pixelSize: 22
                    focusPolicy: Qt.NoFocus
                    onClicked: pagina.riconciliazione.cambiaSegno()
                    ToolTip.visible: hovered
                    ToolTip.text: qsTr("Saldo negativo")
                    Accessible.name: qsTr("Cambia segno")
                }
                CampoTesto {
                    Layout.fillWidth: true
                    importo: true
                    valoreImporto: pagina.riconciliazione.saldoRealeTesto
                    onImportoModificato: (valore) => pagina.riconciliazione.saldoRealeTesto = valore
                    readOnly: !pagina.tastieraDiSistema
                    segnaposto: "0,00"
                    horizontalAlignment: TextInput.AlignRight
                    font.pixelSize: 30
                    font.bold: true
                    inputMethodHints: Qt.ImhFormattedNumbersOnly
                }
                Label { text: "€"; font.pixelSize: 26; color: Stile.testoSecondario }
            }
            Tastierino {
                Layout.fillWidth: true
                visible: !pagina.tastieraDiSistema
                onCarattere: (valore) => pagina.riconciliazione.aggiungiCarattere(valore)
                onCancella: pagina.riconciliazione.cancellaCarattere()
            }

            // --- Confronto -------------------------------------------------------------
            Pane {
                Layout.fillWidth: true
                padding: 16
                Material.elevation: 0
                Material.roundedScale: Material.ExtraLargeScale
                Material.background: Stile.superficie

                GridLayout {
                    anchors.fill: parent
                    columns: 2
                    rowSpacing: 6

                    Label { text: qsTr("Saldo calcolato dall'app"); color: Stile.testoSecondario }
                    Label {
                        Layout.alignment: Qt.AlignRight
                        text: pagina.riconciliazione.saldoCalcolato
                        font.bold: true
                    }
                    Label {
                        visible: pagina.riconciliazione.anteprimaValida
                        text: qsTr("Discrepanza (app − banca)")
                        color: Stile.testoSecondario
                    }
                    Label {
                        visible: pagina.riconciliazione.anteprimaValida
                        Layout.alignment: Qt.AlignRight
                        text: pagina.riconciliazione.discrepanza
                        font.bold: true
                        font.pixelSize: 18
                        color: pagina.riconciliazione.segnoDiscrepanza === 0 ? Stile.entrata : Stile.avviso
                    }
                    Label {
                        Layout.columnSpan: 2
                        Layout.fillWidth: true
                        visible: pagina.riconciliazione.anteprimaValida
                        text: pagina.riconciliazione.spiegazione
                        wrapMode: Text.WordWrap
                    }
                }
            }

            CampoTesto {
                Layout.fillWidth: true
                placeholderText: qsTr("Nota (facoltativa)")
                text: pagina.riconciliazione.nota
                onTextEdited: pagina.riconciliazione.nota = text
            }

            Label {
                Layout.fillWidth: true
                visible: pagina.riconciliazione.errori.length > 0
                text: pagina.riconciliazione.errori
                color: Stile.pericolo
                wrapMode: Text.WordWrap
            }

            Button {
                Layout.fillWidth: true
                text: qsTr("Registra la riconciliazione")
                highlighted: true
                font.capitalization: Font.MixedCase
                enabled: pagina.riconciliazione.anteprimaValida
                onClicked: pagina.riconciliazione.salva()
            }

            // --- Storico -----------------------------------------------------------------
            Label {
                Layout.topMargin: 12
                text: qsTr("Riconciliazioni registrate")
                font.bold: true
                font.pixelSize: 16
            }
            Label {
                Layout.fillWidth: true
                text: qsTr("La discrepanza si ricalcola con i movimenti attuali: se correggi un movimento, si aggiorna anche qui. Tocca una riconciliazione per eliminarla.")
                color: Stile.testoSecondario
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }

            Repeater {
                id: righeStorico
                model: pagina.riconciliazione.storico

                delegate: ItemDelegate {
                    id: voce
                    required property var idRiconciliazione
                    required property string dataTesto
                    required property string saldoReale
                    required property string saldoCalcolato
                    required property string discrepanza
                    required property int segno
                    required property string nota

                    Layout.fillWidth: true
                    onClicked: confermaElimina.apri(idRiconciliazione,
                        qsTr("%1 · banca %2").arg(dataTesto).arg(saldoReale))

                    contentItem: RowLayout {
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 0
                            Label { text: voce.dataTesto; font.bold: true }
                            Label {
                                Layout.fillWidth: true
                                text: qsTr("banca %1 · app %2").arg(voce.saldoReale).arg(voce.saldoCalcolato)
                                    + (voce.nota.length > 0 ? " · " + voce.nota : "")
                                color: Stile.testoSecondario
                                font.pixelSize: 12
                                elide: Text.ElideRight
                            }
                        }
                        Label {
                            text: voce.discrepanza
                            font.bold: true
                            color: voce.segno === 0 ? Stile.entrata : Stile.avviso
                        }
                    }
                }
            }

            Label {
                visible: righeStorico.count === 0
                text: qsTr("Nessuna riconciliazione registrata.")
                color: Stile.testoSecondario
            }

            Item { Layout.preferredHeight: 16 }
        }
    }

    DialogoData {
        id: dialogoData
        onScelta: (dataIso) => pagina.riconciliazione.dataIso = dataIso
    }

    // --- Conferma dell'eliminazione ----------------------------------------------

    DialogoBase {
        id: confermaElimina
        property var idVoce: 0
        property string descrizione: ""
        function apri(id, testo) {
            idVoce = id
            descrizione = testo
            open()
        }
        title: qsTr("Eliminare la riconciliazione?")
        standardButtons: Dialog.Cancel | Dialog.Ok

        Label {
            width: confermaElimina.larghezzaContenuto
            wrapMode: Text.WordWrap
            text: qsTr("%1\n\nI movimenti e i saldi non cambiano.").arg(confermaElimina.descrizione)
        }
        Component.onCompleted: standardButton(Dialog.Ok).text = qsTr("Elimina")
        onAccepted: pagina.riconciliazione.elimina(idVoce)
    }

    Shortcut {
        sequences: [StandardKey.Cancel]
        onActivated: pagina.chiudi()
    }
}
