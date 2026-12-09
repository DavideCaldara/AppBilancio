pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Aggiungi o modifica un movimento. Obiettivo: pochi tocchi.
Page {
    id: pagina

    required property ModuloMovimentoViewModel modulo
    property bool largo: false

    signal chiudi()
    signal eliminaMovimento(var idMovimento)
    signal rendiRicorrente(var idMovimento)

    // Su telefono l'importo si compone solo con il tastierino, senza la tastiera di sistema.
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
                ToolTip.visible: hovered
                ToolTip.text: qsTr("Torna ai movimenti senza salvare")
            }
            Label {
                Layout.fillWidth: true
                text: pagina.modulo.modifica ? qsTr("Modifica movimento") : qsTr("Nuovo movimento")
                font.pixelSize: 18
                font.bold: true
                elide: Text.ElideRight
            }
            ToolButton {
                visible: pagina.modulo.modifica
                text: qsTr("Elimina")
                Material.foreground: Stile.pericolo
                onClicked: pagina.eliminaMovimento(pagina.modulo.idMovimento)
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
            spacing: 14

            Item { Layout.preferredHeight: 2 }

            // --- Tipo -----------------------------------------------------------
            SceltaSegmentata {
                id: schedeTipo
                Layout.fillWidth: true
                readonly property var tipi: ["uscita", "entrata", "trasferimento"]
                etichette: [qsTr("Uscita"), qsTr("Entrata"), qsTr("Investimento")]
                indice: tipi.indexOf(pagina.modulo.tipo)
                onScelto: (i) => pagina.modulo.tipo = tipi[i]
            }

            // --- Importo (per primo) ------------------------------------------
            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                CampoTesto {
                    id: campoImporto
                    Layout.fillWidth: true
                    importo: true
                    valoreImporto: pagina.modulo.importoTesto
                    onImportoModificato: (valore) => pagina.modulo.importoTesto = valore
                    readOnly: !pagina.tastieraDiSistema
                    segnaposto: "0,00"
                    horizontalAlignment: TextInput.AlignRight
                    font.pixelSize: 34
                    font.bold: true
                    color: Stile.coloreImporto(pagina.modulo.tipo, pagina.modulo.tipo === "entrata" ? 1 : -1)
                    inputMethodHints: Qt.ImhFormattedNumbersOnly
                    Component.onCompleted: if (pagina.tastieraDiSistema) forceActiveFocus()
                }
                Label {
                    text: "€"
                    font.pixelSize: 30
                    color: Stile.testoSecondario
                }
            }

            Tastierino {
                Layout.fillWidth: true
                onCarattere: (valore) => pagina.modulo.aggiungiCarattere(valore)
                onCancella: pagina.modulo.cancellaCarattere()
            }

            // --- Descrizione con autocompletamento ----------------------------
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0

                CampoTesto {
                    id: campoDescrizione
                    Layout.fillWidth: true
                    placeholderText: qsTr("Descrizione")
                    text: pagina.modulo.descrizione
                    onTextEdited: pagina.modulo.descrizione = text
                    Keys.onDownPressed: if (listaSuggerimenti.count > 0) listaSuggerimenti.forceActiveFocus()
                }

                ListView {
                    id: listaSuggerimenti
                    Layout.fillWidth: true
                    Layout.preferredHeight: contentHeight
                    // Il viewmodel svuota i suggerimenti dopo una scelta.
                    visible: count > 0
                    interactive: false
                    model: pagina.modulo.suggerimenti
                    keyNavigationEnabled: true

                    delegate: ItemDelegate {
                        required property int index
                        required property string modelData
                        width: listaSuggerimenti.width
                        text: modelData
                        highlighted: ListView.isCurrentItem && listaSuggerimenti.activeFocus
                        onClicked: pagina.modulo.scegliSuggerimento(index)
                        Keys.onReturnPressed: pagina.modulo.scegliSuggerimento(index)
                    }
                }
            }

            // --- Categoria: più usate, poi per gruppo ------------------------------
            ColumnLayout {
                Layout.fillWidth: true
                visible: pagina.modulo.tipo !== "trasferimento"
                spacing: 6

                Label {
                    text: qsTr("Categoria")
                    font.pixelSize: 15
                    font.bold: true
                }
                SceltaCategoria {
                    Layout.fillWidth: true
                    modello: pagina.modulo.categorie
                    categoriaId: pagina.modulo.categoriaId
                    onScelta: (idCategoria) => pagina.modulo.categoriaId = idCategoria
                }

                // Carburante: km e litri per il registro benzina (facoltativi).
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.topMargin: 6
                    visible: pagina.modulo.carburante
                    spacing: 6
                    Label {
                        text: qsTr("Registro benzina")
                        color: Stile.testoSecondario
                        font.pixelSize: 13
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        CampoTesto {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 3
                            placeholderText: qsTr("Km sul contachilometri")
                            inputMethodHints: Qt.ImhDigitsOnly
                            text: pagina.modulo.kmTesto
                            onTextEdited: pagina.modulo.kmTesto = text
                        }
                        CampoTesto {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 2
                            placeholderText: qsTr("Litri")
                            inputMethodHints: Qt.ImhFormattedNumbersOnly
                            text: pagina.modulo.litriTesto
                            onTextEdited: pagina.modulo.litriTesto = text
                        }
                    }
                }
            }

            // --- Rimborso di una spesa (solo entrate) --------------------------------
            ColumnLayout {
                Layout.fillWidth: true
                visible: pagina.modulo.tipo === "entrata"
                spacing: 4

                Label {
                    text: qsTr("Rimborso di una spesa")
                    color: Stile.testoSecondario
                    font.pixelSize: 13
                }
                RowLayout {
                    Layout.fillWidth: true
                    visible: pagina.modulo.rimborsaId !== 0
                    Label {
                        Layout.fillWidth: true
                        text: pagina.modulo.rimborsaTesto
                        wrapMode: Text.WordWrap
                    }
                    PulsanteIcona {
                        nomeIcona: "chiudi"
                        aiuto: qsTr("Togli il collegamento")
                        onClicked: pagina.modulo.scollegaSpesa()
                    }
                }
                Button {
                    visible: pagina.modulo.rimborsaId === 0
                    flat: true
                    text: qsTr("Collega alla spesa rimborsata")
                    font.capitalization: Font.MixedCase
                    onClicked: dialogoSpese.open()
                }
                Label {
                    Layout.fillWidth: true
                    visible: pagina.modulo.rimborsaId !== 0
                    text: qsTr("Registralo con la data in cui i soldi arrivano sul conto corrente: nelle statistiche conta comunque nel mese della spesa.")
                    color: Stile.testoSecondario
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }
            }

            // --- Trasferimento ------------------------------------------------------
            ColumnLayout {
                Layout.fillWidth: true
                visible: pagina.modulo.tipo === "trasferimento"
                spacing: 2

                SceltaStrumento {
                    Layout.fillWidth: true
                    strumenti: pagina.modulo.strumenti
                    strumentoId: pagina.modulo.strumentoId
                    onScelto: (idStrumento) => pagina.modulo.strumentoId = idStrumento
                }
                // Il testo contiene i nomi di conto e strumento: va a capo.
                RadioButton {
                    id: sceltaVersamento
                    text: pagina.modulo.descrizioneVersamento
                    checked: pagina.modulo.versoInvestimenti
                    onClicked: pagina.modulo.versoInvestimenti = true
                    Layout.fillWidth: true
                    contentItem: Label {
                        text: sceltaVersamento.text
                        font: sceltaVersamento.font
                        wrapMode: Text.WordWrap
                        verticalAlignment: Text.AlignVCenter
                        leftPadding: sceltaVersamento.indicator.width + sceltaVersamento.spacing
                    }
                }
                RadioButton {
                    id: sceltaPrelievo
                    text: pagina.modulo.descrizionePrelievo
                    checked: !pagina.modulo.versoInvestimenti
                    onClicked: pagina.modulo.versoInvestimenti = false
                    Layout.fillWidth: true
                    contentItem: Label {
                        text: sceltaPrelievo.text
                        font: sceltaPrelievo.font
                        wrapMode: Text.WordWrap
                        verticalAlignment: Text.AlignVCenter
                        leftPadding: sceltaPrelievo.indicator.width + sceltaPrelievo.spacing
                    }
                }
                Label {
                    Layout.fillWidth: true
                    text: qsTr("Con uno strumento, il versamento ne aumenta il versato e il prelievo lo riduce. I trasferimenti non sono mai spesa.")
                    color: Stile.testoSecondario
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }
            }

            // --- Data ---------------------------------------------------------------
            RowLayout {
                Layout.fillWidth: true
                spacing: 4

                Label {
                    text: qsTr("Data")
                    color: Stile.testoSecondario
                }
                Button {
                    Layout.fillWidth: true
                    text: pagina.modulo.dataTesto
                    flat: true
                    font.capitalization: Font.MixedCase
                    onClicked: {
                        dialogoData.dataIso = pagina.modulo.dataIso
                        dialogoData.open()
                    }
                }
                ToolButton {
                    text: "− 1"
                    onClicked: pagina.modulo.spostaData(-1)
                    ToolTip.visible: hovered
                    ToolTip.text: qsTr("Giorno precedente")
                }
                ToolButton {
                    text: "+ 1"
                    onClicked: pagina.modulo.spostaData(1)
                    ToolTip.visible: hovered
                    ToolTip.text: qsTr("Giorno successivo")
                }
            }

            // --- Altre opzioni ------------------------------------------------------
            Button {
                id: altreOpzioni
                property bool aperte: pagina.modulo.nota.length > 0 || pagina.modulo.esclusa
                flat: true
                text: aperte ? qsTr("Nascondi altre opzioni") : qsTr("Altre opzioni")
                font.capitalization: Font.MixedCase
                onClicked: aperte = !aperte
            }

            ColumnLayout {
                Layout.fillWidth: true
                visible: altreOpzioni.aperte
                spacing: 4

                CampoTesto {
                    Layout.fillWidth: true
                    placeholderText: qsTr("Nota")
                    text: pagina.modulo.nota
                    onTextEdited: pagina.modulo.nota = text
                }
                // Testo a capo e interruttore a destra: un Switch con il testo lungo
                // non si restringe e su telefono allargava la pagina oltre lo schermo.
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 12

                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Escludi dalle statistiche (movimento straordinario)")
                        wrapMode: Text.WordWrap
                        TapHandler {
                            onTapped: pagina.modulo.esclusa = !pagina.modulo.esclusa
                        }
                    }
                    Switch {
                        checked: pagina.modulo.esclusa
                        onToggled: pagina.modulo.esclusa = checked
                    }
                }
            }

            Label {
                Layout.fillWidth: true
                visible: pagina.modulo.avvisi.length > 0
                text: pagina.modulo.avvisi
                color: Stile.avviso
                wrapMode: Text.WordWrap
            }

            Label {
                Layout.fillWidth: true
                visible: pagina.modulo.errori.length > 0
                text: pagina.modulo.errori
                color: Stile.pericolo
                wrapMode: Text.WordWrap
            }

            // Da un movimento salvato: una regola che lo ripete ogni mese.
            Button {
                Layout.fillWidth: true
                visible: pagina.modulo.modifica && pagina.modulo.rimborsaId === 0
                flat: true
                text: qsTr("Rendi ricorrente (crea una regola mensile)")
                font.capitalization: Font.MixedCase
                onClicked: pagina.rendiRicorrente(pagina.modulo.idMovimento)
            }

            // Da una spesa già salvata: registra subito chi te la restituisce.
            Button {
                Layout.fillWidth: true
                visible: pagina.modulo.modifica && pagina.modulo.tipo === "uscita"
                text: qsTr("Aggiungi rimborso di questa spesa")
                font.capitalization: Font.MixedCase
                onClicked: pagina.modulo.nuovoRimborsoDi(pagina.modulo.idMovimento)
            }

            // --- Salvataggio --------------------------------------------------------
            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Button {
                    Layout.fillWidth: true
                    visible: !pagina.modulo.modifica
                    text: qsTr("Salva e aggiungi un altro")
                    font.capitalization: Font.MixedCase
                    onClicked: {
                        if (pagina.modulo.salvaEAggiungiAltro()) {
                            avvisoSalvato.open()
                            if (pagina.tastieraDiSistema)
                                campoImporto.forceActiveFocus()
                        }
                    }
                }
                Button {
                    Layout.fillWidth: true
                    text: qsTr("Salva")
                    highlighted: true
                    font.capitalization: Font.MixedCase
                    onClicked: if (pagina.modulo.salva()) pagina.chiudi()
                }
            }

            Item { Layout.preferredHeight: 16 }
        }
    }

    DialogoSpese {
        id: dialogoSpese
        sorgente: pagina.modulo
    }

    DialogoData {
        id: dialogoData
        onScelta: (dataIso) => pagina.modulo.dataIso = dataIso
    }

    ToolTip {
        id: avvisoSalvato
        text: qsTr("Movimento salvato. Inserisci il prossimo.")
        timeout: 2000
        x: (pagina.width - width) / 2
        y: pagina.height - height - 24
    }

    Shortcut {
        sequences: [StandardKey.Cancel]
        onActivated: pagina.chiudi()
    }
}
