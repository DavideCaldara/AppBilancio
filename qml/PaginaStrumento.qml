pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Uno strumento: dati, situazione, aggiornamento del valore e storico delle valutazioni.
Page {
    id: pagina

    required property StrumentoViewModel strumento
    property bool largo: false

    signal chiudi()

    // Quale data sta scegliendo il calendario: "apertura" o "valore".
    property string dataInScelta: "valore"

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
                text: pagina.strumento.modifica ? pagina.strumento.nome : qsTr("Nuovo strumento")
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

            Item { Layout.preferredHeight: 2 }

            // --- Situazione e aggiornamento del valore (strumento salvato) ----------------
            Pane {
                Layout.fillWidth: true
                visible: pagina.strumento.modifica
                padding: 16
                Material.elevation: 0
                Material.roundedScale: Material.ExtraLargeScale
                Material.background: Stile.superficie

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        rowSpacing: 4
                        Label { text: qsTr("Valore attuale"); color: Stile.testoSecondario }
                        Label { Layout.alignment: Qt.AlignRight; text: pagina.strumento.valore; font.bold: true; font.pixelSize: 18 }
                        Label { text: qsTr("Versato"); color: Stile.testoSecondario }
                        Label { Layout.alignment: Qt.AlignRight; text: pagina.strumento.versato }
                        Label { text: qsTr("Rendimento"); color: Stile.testoSecondario }
                        Label {
                            Layout.alignment: Qt.AlignRight
                            text: pagina.strumento.rendimento
                            font.bold: true
                            color: pagina.strumento.segnoRendimento > 0 ? Stile.entrata
                                 : (pagina.strumento.segnoRendimento < 0 ? Stile.uscita : Material.foreground)
                        }
                    }

                    Label { Layout.topMargin: 6; text: qsTr("Aggiorna il valore"); font.bold: true }
                    RowLayout {
                        Layout.fillWidth: true
                        CampoTesto {
                            Layout.fillWidth: true
                            placeholderText: qsTr("Valore di mercato")
                            text: pagina.strumento.nuovoValoreTesto
                            onTextEdited: pagina.strumento.nuovoValoreTesto = text
                            inputMethodHints: Qt.ImhFormattedNumbersOnly
                            horizontalAlignment: TextInput.AlignRight
                        }
                        Label { text: "€"; color: Stile.testoSecondario }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: qsTr("al"); color: Stile.testoSecondario }
                        Button {
                            Layout.fillWidth: true
                            flat: true
                            text: pagina.strumento.dataValoreTesto
                            font.capitalization: Font.MixedCase
                            onClicked: {
                                pagina.dataInScelta = "valore"
                                dialogoData.dataIso = pagina.strumento.dataValoreIso
                                dialogoData.open()
                            }
                        }
                        Button {
                            text: qsTr("Registra")
                            highlighted: true
                            font.capitalization: Font.MixedCase
                            onClicked: pagina.strumento.registraValore()
                        }
                    }
                }
            }

            // --- Dati dello strumento ------------------------------------------------------
            Label { text: qsTr("Dati dello strumento"); font.bold: true; font.pixelSize: 16 }

            CampoTesto {
                Layout.fillWidth: true
                placeholderText: qsTr("Nome (es. Fondo azionario, Polizza vita)")
                text: pagina.strumento.nome
                onTextEdited: pagina.strumento.nome = text
            }

            RowLayout {
                Layout.fillWidth: true
                Label { text: qsTr("Tipo"); color: Stile.testoSecondario }
                Tendina {
                    Layout.fillWidth: true
                    readonly property var valori: ["fondo", "certificato", "polizza", "previdenza", "altro"]
                    model: [qsTr("Fondo"), qsTr("Certificato"), qsTr("Polizza"), qsTr("Previdenza"), qsTr("Altro")]
                    currentIndex: valori.indexOf(pagina.strumento.tipo)
                    onActivated: (indice) => pagina.strumento.tipo = valori[indice]
                }
            }

            RadioButton {
                text: qsTr("Nel conto investimenti")
                checked: !pagina.strumento.esterno
                onClicked: pagina.strumento.esterno = false
            }
            RadioButton {
                id: sceltaEsterno
                text: qsTr("Esterno (polizze, fondi pensione fuori dal conto)")
                checked: pagina.strumento.esterno
                onClicked: pagina.strumento.esterno = true
                Layout.fillWidth: true
                contentItem: Label {
                    text: sceltaEsterno.text
                    font: sceltaEsterno.font
                    wrapMode: Text.WordWrap
                    verticalAlignment: Text.AlignVCenter
                    leftPadding: sceltaEsterno.indicator.width + sceltaEsterno.spacing
                }
            }

            CampoTesto {
                Layout.fillWidth: true
                placeholderText: qsTr("Identificativo (ISIN o numero di polizza, facoltativo)")
                text: pagina.strumento.identificativo
                onTextEdited: pagina.strumento.identificativo = text
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 12

                Label { text: qsTr("Versato prima dell'app"); color: Stile.testoSecondario }
                CampoTesto {
                    Layout.fillWidth: true
                    placeholderText: "0,00"
                    text: pagina.strumento.versatoInizialeTesto
                    onTextEdited: pagina.strumento.versatoInizialeTesto = text
                    inputMethodHints: Qt.ImhFormattedNumbersOnly
                    horizontalAlignment: TextInput.AlignRight
                }

                Label {
                    visible: !pagina.strumento.modifica
                    text: qsTr("Valore attuale")
                    color: Stile.testoSecondario
                }
                CampoTesto {
                    visible: !pagina.strumento.modifica
                    Layout.fillWidth: true
                    placeholderText: qsTr("uguale al versato")
                    text: pagina.strumento.valoreInizialeTesto
                    onTextEdited: pagina.strumento.valoreInizialeTesto = text
                    inputMethodHints: Qt.ImhFormattedNumbersOnly
                    horizontalAlignment: TextInput.AlignRight
                }

                Label { text: qsTr("Aperto il"); color: Stile.testoSecondario }
                Button {
                    Layout.fillWidth: true
                    flat: true
                    text: pagina.strumento.dataAperturaTesto
                    font.capitalization: Font.MixedCase
                    onClicked: {
                        pagina.dataInScelta = "apertura"
                        dialogoData.dataIso = pagina.strumento.dataAperturaIso
                        dialogoData.open()
                    }
                }
            }

            Label {
                Layout.fillWidth: true
                text: qsTr("Il versato cresce con i versamenti registrati come investimento verso questo strumento e cala con i prelievi.")
                color: Stile.testoSecondario
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }

            Switch {
                id: interruttoreChiuso
                visible: pagina.strumento.modifica
                text: qsTr("Strumento chiuso (non conta nel patrimonio)")
                Layout.fillWidth: true
                contentItem: Label {
                    text: interruttoreChiuso.text
                    font: interruttoreChiuso.font
                    wrapMode: Text.WordWrap
                    verticalAlignment: Text.AlignVCenter
                    leftPadding: interruttoreChiuso.indicator.width + interruttoreChiuso.spacing
                }
                checked: pagina.strumento.archiviato
                onToggled: pagina.strumento.archiviato = checked
            }

            Switch {
                text: qsTr("Escludi dal patrimonio")
                checked: pagina.strumento.esclusoDalPatrimonio
                onToggled: pagina.strumento.esclusoDalPatrimonio = checked
            }

            Label {
                Layout.fillWidth: true
                visible: pagina.strumento.errori.length > 0
                text: pagina.strumento.errori
                color: Stile.pericolo
                wrapMode: Text.WordWrap
            }

            Button {
                Layout.fillWidth: true
                text: pagina.strumento.modifica ? qsTr("Salva le modifiche") : qsTr("Crea lo strumento")
                highlighted: true
                font.capitalization: Font.MixedCase
                onClicked: {
                    const nuovo = !pagina.strumento.modifica
                    if (pagina.strumento.salva() && nuovo)
                        pagina.chiudi()
                }
            }

            // --- Storico delle valutazioni ----------------------------------------------------
            Label {
                visible: pagina.strumento.modifica
                Layout.topMargin: 8
                text: qsTr("Valutazioni")
                font.bold: true
                font.pixelSize: 16
            }
            Label {
                visible: pagina.strumento.modifica && pagina.strumento.valutazioni.length > 0
                Layout.fillWidth: true
                text: qsTr("Tocca una valutazione per eliminarla.")
                color: Stile.testoSecondario
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }

            Repeater {
                model: pagina.strumento.modifica ? pagina.strumento.valutazioni : []

                delegate: ItemDelegate {
                    id: valutazione
                    required property var modelData
                    Layout.fillWidth: true
                    onClicked: confermaElimina.apri(modelData.idValutazione,
                        qsTr("%1 · %2").arg(modelData.data).arg(modelData.valore))

                    contentItem: RowLayout {
                        Label { Layout.fillWidth: true; text: valutazione.modelData.data }
                        Label { text: valutazione.modelData.valore; font.bold: true }
                    }
                }
            }

            Item { Layout.preferredHeight: 16 }
        }
    }

    DialogoData {
        id: dialogoData
        onScelta: (dataIso) => {
            if (pagina.dataInScelta === "apertura")
                pagina.strumento.dataAperturaIso = dataIso
            else
                pagina.strumento.dataValoreIso = dataIso
        }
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
        title: qsTr("Eliminare la valutazione?")
        standardButtons: Dialog.Cancel | Dialog.Ok

        Label {
            width: confermaElimina.larghezzaContenuto
            wrapMode: Text.WordWrap
            text: qsTr("%1\n\nIl valore attuale e il rendimento si ricalcolano con le valutazioni rimaste.").arg(confermaElimina.descrizione)
        }
        Component.onCompleted: standardButton(Dialog.Ok).text = qsTr("Elimina")
        onAccepted: pagina.strumento.eliminaValutazione(idVoce)
    }

    Shortcut {
        sequences: [StandardKey.Cancel]
        onActivated: pagina.chiudi()
    }
}
