import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Crea o modifica una regola ricorrente.
Page {
    id: pagina

    required property RegolaViewModel regola
    property bool largo: false

    signal chiudi()

    readonly property bool tastieraDiSistema: Qt.platform.os !== "android" && Qt.platform.os !== "ios"
    property bool tutteLeCategorie: false
    // Quale data sta scegliendo il calendario: "inizio" o "fine".
    property string dataInScelta: "inizio"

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
                text: pagina.regola.modifica ? qsTr("Modifica regola") : qsTr("Nuova regola ricorrente")
                font.pixelSize: 18
                font.bold: true
                elide: Text.ElideRight
            }
            ToolButton {
                visible: pagina.regola.modifica
                text: qsTr("Elimina")
                Material.foreground: Stile.pericolo
                onClicked: if (pagina.regola.elimina()) pagina.chiudi()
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

            TextField {
                Layout.fillWidth: true
                placeholderText: qsTr("Nome (es. Telefono, Abbonamento musica)")
                text: pagina.regola.nome
                onTextEdited: pagina.regola.nome = text
            }

            TabBar {
                Layout.fillWidth: true
                readonly property var tipi: ["uscita", "entrata", "trasferimento"]
                currentIndex: tipi.indexOf(pagina.regola.tipo)
                onCurrentIndexChanged: if (currentIndex >= 0) pagina.regola.tipo = tipi[currentIndex]
                TabButton { text: qsTr("Uscita") }
                TabButton { text: qsTr("Entrata") }
                TabButton { text: qsTr("Investimento") }
            }

            // --- Importo -------------------------------------------------------------------
            RowLayout {
                Layout.fillWidth: true
                TextField {
                    Layout.fillWidth: true
                    text: pagina.regola.importoTesto
                    onTextEdited: pagina.regola.importoTesto = text
                    readOnly: !pagina.tastieraDiSistema
                    placeholderText: "0,00"
                    horizontalAlignment: TextInput.AlignRight
                    font.pixelSize: 30
                    font.bold: true
                    color: Stile.coloreImporto(pagina.regola.tipo, pagina.regola.tipo === "entrata" ? 1 : -1)
                    inputMethodHints: Qt.ImhFormattedNumbersOnly
                }
                Label { text: "€"; font.pixelSize: 26; color: Stile.testoSecondario }
            }
            Tastierino {
                Layout.fillWidth: true
                visible: !pagina.tastieraDiSistema
                onCarattere: (valore) => pagina.regola.aggiungiCarattere(valore)
                onCancella: pagina.regola.cancellaCarattere()
            }

            // --- Categoria o direzione ------------------------------------------------------
            ColumnLayout {
                Layout.fillWidth: true
                visible: pagina.regola.tipo !== "trasferimento"
                spacing: 6
                Label { text: qsTr("Categoria"); color: Stile.testoSecondario; font.pixelSize: 13 }
                Flow {
                    Layout.fillWidth: true
                    spacing: 6
                    Repeater {
                        model: pagina.regola.categorie
                        delegate: Button {
                            required property var idCategoria
                            required property string nome
                            required property string gruppo
                            required property bool inEvidenza
                            readonly property bool scelta: idCategoria === pagina.regola.categoriaId
                            visible: inEvidenza || pagina.tutteLeCategorie || scelta
                            text: nome
                            flat: !scelta
                            highlighted: scelta
                            font.capitalization: Font.MixedCase
                            Material.roundedScale: Material.FullScale
                            onClicked: pagina.regola.categoriaId = idCategoria
                            ToolTip.visible: hovered
                            ToolTip.text: gruppo
                            ToolTip.delay: 600
                        }
                    }
                }
                Button {
                    flat: true
                    text: pagina.tutteLeCategorie ? qsTr("Mostra solo le più usate") : qsTr("Mostra tutte le categorie")
                    font.capitalization: Font.MixedCase
                    onClicked: pagina.tutteLeCategorie = !pagina.tutteLeCategorie
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                visible: pagina.regola.tipo === "trasferimento"
                SceltaStrumento {
                    Layout.fillWidth: true
                    strumenti: pagina.regola.strumenti
                    strumentoId: pagina.regola.strumentoId
                    onScelto: (idStrumento) => pagina.regola.strumentoId = idStrumento
                }
                RadioButton {
                    text: qsTr("Versamento (dal conto corrente)")
                    checked: pagina.regola.versoInvestimenti
                    onClicked: pagina.regola.versoInvestimenti = true
                }
                RadioButton {
                    text: qsTr("Prelievo (verso il conto corrente)")
                    checked: !pagina.regola.versoInvestimenti
                    onClicked: pagina.regola.versoInvestimenti = false
                }
            }

            // --- Frequenza -------------------------------------------------------------------
            Label { text: qsTr("Quando si ripete"); color: Stile.testoSecondario; font.pixelSize: 13 }
            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 12
                rowSpacing: 4

                Label { text: qsTr("Ogni") }
                RowLayout {
                    SpinBox {
                        from: 1
                        to: 366
                        value: pagina.regola.intervallo
                        editable: true
                        onValueModified: pagina.regola.intervallo = value
                    }
                    ComboBox {
                        Layout.fillWidth: true
                        readonly property var valori: ["giornaliera", "settimanale", "mensile", "annuale"]
                        model: pagina.regola.intervallo === 1
                               ? [qsTr("giorno"), qsTr("settimana"), qsTr("mese"), qsTr("anno")]
                               : [qsTr("giorni"), qsTr("settimane"), qsTr("mesi"), qsTr("anni")]
                        currentIndex: valori.indexOf(pagina.regola.frequenza)
                        onActivated: (indice) => pagina.regola.frequenza = valori[indice]
                    }
                }

                Label {
                    visible: pagina.regola.frequenza === "mensile"
                    text: qsTr("Il giorno")
                }
                RowLayout {
                    visible: pagina.regola.frequenza === "mensile"
                    SpinBox {
                        from: 0
                        to: 31
                        value: pagina.regola.giornoDelMese
                        editable: true
                        textFromValue: (valore) => valore === 0 ? qsTr("inizio") : valore.toString()
                        valueFromText: (testo) => testo === qsTr("inizio") ? 0 : parseInt(testo)
                        onValueModified: pagina.regola.giornoDelMese = value
                    }
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("31 = ultimo giorno nei mesi più corti")
                        color: Stile.testoSecondario
                        font.pixelSize: 12
                        wrapMode: Text.WordWrap
                    }
                }

                Label { text: qsTr("Dal") }
                Button {
                    Layout.fillWidth: true
                    flat: true
                    text: pagina.regola.dataInizioTesto
                    font.capitalization: Font.MixedCase
                    onClicked: {
                        pagina.dataInScelta = "inizio"
                        dialogoData.dataIso = pagina.regola.dataInizioIso
                        dialogoData.open()
                    }
                }

                CheckBox {
                    text: qsTr("Fino al")
                    checked: pagina.regola.conFine
                    onToggled: pagina.regola.conFine = checked
                }
                Button {
                    Layout.fillWidth: true
                    flat: true
                    enabled: pagina.regola.conFine
                    text: pagina.regola.conFine ? pagina.regola.dataFineTesto : qsTr("senza fine")
                    font.capitalization: Font.MixedCase
                    onClicked: {
                        pagina.dataInScelta = "fine"
                        dialogoData.dataIso = pagina.regola.dataFineIso
                        dialogoData.open()
                    }
                }
            }

            Switch {
                text: qsTr("Chiedi conferma prima di registrare")
                checked: pagina.regola.chiediConferma
                onToggled: pagina.regola.chiediConferma = checked
            }
            Switch {
                visible: pagina.regola.modifica
                text: qsTr("Regola attiva")
                checked: pagina.regola.attiva
                onToggled: pagina.regola.attiva = checked
            }

            // --- Anteprima ----------------------------------------------------------------------
            Pane {
                Layout.fillWidth: true
                padding: 12
                Material.elevation: 0
                Material.roundedScale: Material.SmallScale
                Material.background: Stile.superficie
                Label {
                    anchors.fill: parent
                    text: pagina.regola.anteprima
                    wrapMode: Text.WordWrap
                }
            }

            Label {
                Layout.fillWidth: true
                visible: pagina.regola.modifica
                text: qsTr("Le modifiche valgono per le scadenze future: i movimenti già registrati non cambiano.")
                color: Stile.testoSecondario
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }

            Label {
                Layout.fillWidth: true
                visible: pagina.regola.errori.length > 0
                text: pagina.regola.errori
                color: Stile.pericolo
                wrapMode: Text.WordWrap
            }

            Button {
                Layout.fillWidth: true
                text: qsTr("Salva la regola")
                highlighted: true
                font.capitalization: Font.MixedCase
                onClicked: if (pagina.regola.salva()) pagina.chiudi()
            }

            Item { Layout.preferredHeight: 16 }
        }
    }

    DialogoData {
        id: dialogoData
        onScelta: (dataIso) => {
            if (pagina.dataInScelta === "inizio")
                pagina.regola.dataInizioIso = dataIso
            else
                pagina.regola.dataFineIso = dataIso
        }
    }

    Shortcut {
        sequences: [StandardKey.Cancel]
        onActivated: pagina.chiudi()
    }
}
