pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Un salvadanaio: avanzamento, quote, conclusione e dati (nome, obiettivo, data,
// icona, colore). I soldi restano sul conto: è solo un'annotazione.
Page {
    id: pagina

    required property SalvadanaioViewModel salvadanaio
    property bool largo: false

    signal chiudi()

    // Su telefono l'importo della quota si compone con il tastierino.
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
                text: pagina.salvadanaio.modifica ? pagina.salvadanaio.nome : qsTr("Nuovo salvadanaio")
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

            // --- Avanzamento (salvadanaio salvato) -----------------------------------
            Pane {
                Layout.fillWidth: true
                visible: pagina.salvadanaio.modifica
                padding: 18
                Material.elevation: 0
                Material.roundedScale: Material.ExtraLargeScale
                Material.background: Stile.superficie

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 12
                        IconaCategoria {
                            implicitWidth: 44
                            implicitHeight: 44
                            categoria: pagina.salvadanaio.nome
                            colore: pagina.salvadanaio.colore
                            icona: pagina.salvadanaio.icona
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 0
                            Label { text: qsTr("Messi da parte"); color: Stile.testoSecondario; font.pixelSize: 13 }
                            RowLayout {
                                spacing: 6
                                Label { text: pagina.salvadanaio.accantonato; font.pixelSize: 28; font.bold: true }
                                Label {
                                    visible: pagina.salvadanaio.obiettivo.length > 0
                                    Layout.alignment: Qt.AlignBaseline
                                    text: qsTr("di %1").arg(pagina.salvadanaio.obiettivo)
                                    color: Stile.testoSecondario
                                }
                            }
                        }
                    }

                    Barra {
                        Layout.fillWidth: true
                        visible: pagina.salvadanaio.frazione >= 0
                        frazione: pagina.salvadanaio.frazione
                        colore: pagina.salvadanaio.colore
                    }

                    Label {
                        Layout.fillWidth: true
                        visible: !pagina.salvadanaio.concluso
                        text: pagina.salvadanaio.dettaglio
                        font.bold: true
                        wrapMode: Text.WordWrap
                    }
                    Label {
                        Layout.fillWidth: true
                        visible: text.length > 0 && !pagina.salvadanaio.concluso
                        text: pagina.salvadanaio.suggerimento
                        color: Stile.testoSecondario
                        wrapMode: Text.WordWrap
                    }
                    Label {
                        Layout.fillWidth: true
                        visible: text.length > 0
                        text: pagina.salvadanaio.conclusione
                        color: Stile.testoSecondario
                        wrapMode: Text.WordWrap
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.topMargin: 4
                        Button {
                            visible: !pagina.salvadanaio.concluso
                            text: qsTr("+ Aggiungi quota")
                            highlighted: true
                            font.capitalization: Font.MixedCase
                            onClicked: {
                                pagina.salvadanaio.nuovaQuota()
                                dialogoQuota.open()
                            }
                        }
                        Button {
                            visible: !pagina.salvadanaio.concluso
                            text: qsTr("Concludi")
                            flat: true
                            font.capitalization: Font.MixedCase
                            onClicked: dialogoConcludi.open()
                        }
                        Button {
                            visible: pagina.salvadanaio.concluso
                            text: qsTr("Riapri")
                            flat: true
                            font.capitalization: Font.MixedCase
                            onClicked: pagina.salvadanaio.riapri()
                        }
                    }
                }
            }

            Label {
                Layout.fillWidth: true
                visible: pagina.salvadanaio.errori.length > 0
                text: pagina.salvadanaio.errori
                color: Stile.pericolo
                wrapMode: Text.WordWrap
            }

            // --- Quote ------------------------------------------------------------------
            Label {
                visible: pagina.salvadanaio.modifica
                Layout.topMargin: 4
                text: qsTr("Quote")
                font.bold: true
                font.pixelSize: 16
            }
            Label {
                Layout.fillWidth: true
                visible: pagina.salvadanaio.modifica && pagina.salvadanaio.quote.length === 0
                text: qsTr("Nessuna quota. Quando metti da parte dei soldi per questo scopo, aggiungi una quota: i soldi restano sul conto, ma qui risultano impegnati.")
                color: Stile.testoSecondario
                wrapMode: Text.WordWrap
            }

            Pane {
                Layout.fillWidth: true
                visible: pagina.salvadanaio.modifica && pagina.salvadanaio.quote.length > 0
                padding: 4
                Material.elevation: 0
                Material.roundedScale: Material.ExtraLargeScale
                Material.background: Stile.superficie

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 0
                    Repeater {
                        model: pagina.salvadanaio.modifica ? pagina.salvadanaio.quote : []

                        delegate: ItemDelegate {
                            id: quota
                            required property var modelData
                            Layout.fillWidth: true
                            enabled: !pagina.salvadanaio.concluso
                            onClicked: {
                                pagina.salvadanaio.caricaQuota(modelData.idQuota)
                                dialogoQuota.open()
                            }
                            background: Rectangle {
                                radius: Stile.raggioCampo
                                color: quota.pressed ? Stile.tenue : "transparent"
                            }
                            contentItem: RowLayout {
                                spacing: 8
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 0
                                    Label {
                                        Layout.fillWidth: true
                                        text: quota.modelData.chi.length > 0 ? quota.modelData.chi : qsTr("Quota")
                                        elide: Text.ElideRight
                                    }
                                    Label {
                                        Layout.fillWidth: true
                                        text: quota.modelData.nota.length > 0 ? quota.modelData.data + " · " + quota.modelData.nota
                                                                             : quota.modelData.data
                                        color: Stile.testoSecondario
                                        font.pixelSize: 12
                                        elide: Text.ElideRight
                                    }
                                }
                                Label { text: quota.modelData.importo; font.bold: true }
                            }
                        }
                    }
                }
            }

            // --- Dati del salvadanaio -------------------------------------------------------
            Label {
                Layout.topMargin: 8
                text: pagina.salvadanaio.modifica ? qsTr("Dati del salvadanaio") : qsTr("Per cosa metti da parte?")
                font.bold: true
                font.pixelSize: 16
            }

            CampoTesto {
                Layout.fillWidth: true
                placeholderText: qsTr("Nome (es. Vacanza, Regalo, Telefono nuovo)")
                text: pagina.salvadanaio.nome
                onTextEdited: pagina.salvadanaio.nome = text
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 12

                Label { text: qsTr("Obiettivo"); color: Stile.testoSecondario }
                RowLayout {
                    Layout.fillWidth: true
                    CampoTesto {
                        Layout.fillWidth: true
                        placeholderText: qsTr("facoltativo")
                        text: pagina.salvadanaio.obiettivoTesto
                        onTextEdited: pagina.salvadanaio.obiettivoTesto = text
                        inputMethodHints: Qt.ImhFormattedNumbersOnly
                        horizontalAlignment: TextInput.AlignRight
                    }
                    Label { text: "€"; color: Stile.testoSecondario }
                }

                Label { text: qsTr("Entro"); color: Stile.testoSecondario }
                RowLayout {
                    Layout.fillWidth: true
                    Button {
                        Layout.fillWidth: true
                        flat: true
                        text: pagina.salvadanaio.meseObiettivoTesto
                        font.capitalization: Font.MixedCase
                        onClicked: dialogoMese.open()
                    }
                    // Testo esplicito: sul telefono il tooltip non si vede.
                    Button {
                        visible: pagina.salvadanaio.conData
                        flat: true
                        text: qsTr("Togli la data")
                        font.capitalization: Font.MixedCase
                        onClicked: pagina.salvadanaio.impostaMeseObiettivo("")
                    }
                }

                Label { text: qsTr("Aspetto"); color: Stile.testoSecondario }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    AbstractButton {
                        id: pulsanteIcona
                        implicitWidth: 44
                        implicitHeight: 44
                        onClicked: dialogoIcona.open()
                        ToolTip.visible: hovered
                        ToolTip.text: qsTr("Scegli l'icona")
                        contentItem: IconaCategoria {
                            categoria: pagina.salvadanaio.nome.length > 0 ? pagina.salvadanaio.nome : "?"
                            colore: pagina.salvadanaio.colore
                            icona: pagina.salvadanaio.icona
                        }
                    }
                    Button {
                        text: qsTr("Icona")
                        flat: true
                        font.capitalization: Font.MixedCase
                        onClicked: dialogoIcona.open()
                    }
                    Button {
                        text: qsTr("Colore")
                        flat: true
                        font.capitalization: Font.MixedCase
                        onClicked: dialogoColore.open()
                    }
                }
            }

            Label {
                Layout.fillWidth: true
                text: qsTr("Con obiettivo e data l'app ti dice quanto mettere da parte ogni mese.")
                color: Stile.testoSecondario
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }

            Button {
                Layout.fillWidth: true
                text: pagina.salvadanaio.modifica ? qsTr("Salva le modifiche") : qsTr("Crea il salvadanaio")
                highlighted: true
                font.capitalization: Font.MixedCase
                onClicked: if (pagina.salvadanaio.salva()) pagina.chiudi()
            }

            Button {
                Layout.fillWidth: true
                visible: pagina.salvadanaio.modifica
                text: qsTr("Elimina il salvadanaio")
                flat: true
                font.capitalization: Font.MixedCase
                Material.foreground: Stile.pericolo
                onClicked: confermaElimina.open()
            }

            Item { Layout.preferredHeight: 16 }
        }
    }

    // Barra di avanzamento nel colore del salvadanaio.
    component Barra: Rectangle {
        id: barra
        property real frazione: 0
        property string colore
        implicitHeight: 10
        radius: 5
        color: Stile.separatore
        Rectangle {
            width: barra.width * Math.max(0, Math.min(1, barra.frazione))
            height: barra.height
            radius: barra.radius
            color: barra.colore.length > 0 ? barra.colore : Stile.accento
            Behavior on width { NumberAnimation { duration: 400; easing.type: Easing.OutCubic } }
        }
    }

    // --- Quota --------------------------------------------------------------------

    Dialog {
        id: dialogoQuota
        title: pagina.salvadanaio.quotaInModifica ? qsTr("Modifica quota") : qsTr("Nuova quota")
        modal: true
        anchors.centerIn: Overlay.overlay
        width: Math.min(420, (Overlay.overlay ? Overlay.overlay.width : 420) - 24)

        ColumnLayout {
            width: Math.min(420, (Overlay.overlay ? Overlay.overlay.width : 420) - 24) - 48
            spacing: 8

            RowLayout {
                Layout.fillWidth: true
                CampoTesto {
                    id: campoImporto
                    Layout.fillWidth: true
                    importo: true
                    valoreImporto: pagina.salvadanaio.quotaImportoTesto
                    onImportoModificato: (valore) => pagina.salvadanaio.quotaImportoTesto = valore
                    readOnly: !pagina.tastieraDiSistema
                    segnaposto: "0,00"
                    horizontalAlignment: TextInput.AlignRight
                    font.pixelSize: 26
                    font.bold: true
                    inputMethodHints: Qt.ImhFormattedNumbersOnly
                }
                Label { text: "€"; font.pixelSize: 22; color: Stile.testoSecondario }
            }
            Tastierino {
                Layout.fillWidth: true
                visible: !pagina.tastieraDiSistema
                onCarattere: (valore) => pagina.salvadanaio.aggiungiCarattere(valore)
                onCancella: pagina.salvadanaio.cancellaCarattere()
            }

            RowLayout {
                Layout.fillWidth: true
                Label { text: qsTr("Data"); color: Stile.testoSecondario }
                Button {
                    Layout.fillWidth: true
                    flat: true
                    text: pagina.salvadanaio.quotaDataTesto
                    font.capitalization: Font.MixedCase
                    onClicked: {
                        dialogoData.dataIso = pagina.salvadanaio.quotaDataIso
                        dialogoData.open()
                    }
                }
            }

            Label { text: qsTr("Chi l'ha messa"); color: Stile.testoSecondario; font.pixelSize: 13 }
            CampoTesto {
                Layout.fillWidth: true
                segnaposto: qsTr("Scrivi un nome o tocca qui sotto (vuoto = Io)")
                text: pagina.salvadanaio.quotaChi
                onTextEdited: pagina.salvadanaio.quotaChi = text
            }
            Flow {
                Layout.fillWidth: true
                spacing: 6
                Repeater {
                    model: pagina.salvadanaio.nomiUsati
                    delegate: Button {
                        required property string modelData
                        text: modelData
                        flat: true
                        highlighted: modelData === pagina.salvadanaio.quotaChi
                                     || (pagina.salvadanaio.quotaChi.trim().length === 0 && modelData === qsTr("Io"))
                        font.capitalization: Font.MixedCase
                        onClicked: pagina.salvadanaio.quotaChi = modelData
                        onPressAndHold: pagina.salvadanaio.nascondiNome(modelData)
                    }
                }
            }
            Label {
                Layout.fillWidth: true
                visible: pagina.salvadanaio.nomiUsati.length > 1
                text: qsTr("Tieni premuto un nome per toglierlo dai suggerimenti.")
                color: Stile.testoSecondario
                font.pixelSize: 11
                wrapMode: Text.WordWrap
            }
            CampoTesto {
                Layout.fillWidth: true
                placeholderText: qsTr("Nota (facoltativa)")
                text: pagina.salvadanaio.quotaNota
                onTextEdited: pagina.salvadanaio.quotaNota = text
            }

            Label {
                Layout.fillWidth: true
                visible: text.length > 0
                text: pagina.salvadanaio.erroriQuota
                color: Stile.pericolo
                wrapMode: Text.WordWrap
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 4
                Button {
                    visible: pagina.salvadanaio.quotaInModifica
                    text: qsTr("Elimina")
                    flat: true
                    font.capitalization: Font.MixedCase
                    Material.foreground: Stile.pericolo
                    onClicked: {
                        pagina.salvadanaio.eliminaQuota()
                        dialogoQuota.close()
                    }
                }
                Item { Layout.fillWidth: true }
                Button {
                    text: qsTr("Annulla")
                    flat: true
                    font.capitalization: Font.MixedCase
                    onClicked: dialogoQuota.close()
                }
                Button {
                    text: qsTr("Salva")
                    highlighted: true
                    font.capitalization: Font.MixedCase
                    onClicked: if (pagina.salvadanaio.salvaQuota()) dialogoQuota.close()
                }
            }
        }
    }

    DialogoData {
        id: dialogoData
        onScelta: (dataIso) => pagina.salvadanaio.quotaDataIso = dataIso
    }

    DialogoMese {
        id: dialogoMese
        meseIso: pagina.salvadanaio.meseObiettivoIso
        onScelto: (dataIso) => pagina.salvadanaio.impostaMeseObiettivo(dataIso)
    }

    // --- Icona e colore --------------------------------------------------------------

    Dialog {
        id: dialogoIcona
        title: qsTr("Icona del salvadanaio")
        modal: true
        anchors.centerIn: Overlay.overlay
        width: Math.min(420, (Overlay.overlay ? Overlay.overlay.width : 420) - 32)
        standardButtons: Dialog.Cancel

        SceltaIcona {
            implicitWidth: Math.min(420, (Overlay.overlay ? Overlay.overlay.width : 420) - 32) - 48
            implicitHeight: Math.min(360, (Overlay.overlay ? Overlay.overlay.height : 600) - 240)
            icone: pagina.salvadanaio.iconeDisponibili
            colore: pagina.salvadanaio.colore
            scelta: pagina.salvadanaio.icona
            onSceltaFatta: (i) => {
                pagina.salvadanaio.icona = i
                dialogoIcona.close()
            }
        }
    }

    Dialog {
        id: dialogoColore
        title: qsTr("Colore del salvadanaio")
        modal: true
        anchors.centerIn: Overlay.overlay
        width: Math.min(420, (Overlay.overlay ? Overlay.overlay.width : 420) - 32)
        standardButtons: Dialog.Cancel

        TavolozzaColori {
            width: Math.min(420, (Overlay.overlay ? Overlay.overlay.width : 420) - 32) - 48
            colori: pagina.salvadanaio.coloriProposti
            scelto: pagina.salvadanaio.colore
            onScelta: (c) => {
                pagina.salvadanaio.colore = c
                dialogoColore.close()
            }
        }
    }

    // --- Conclusione ----------------------------------------------------------------

    Dialog {
        id: dialogoConcludi
        title: qsTr("Concludere il salvadanaio?")
        modal: true
        anchors.centerIn: Overlay.overlay
        width: Math.min(420, (Overlay.overlay ? Overlay.overlay.width : 420) - 32)
        standardButtons: Dialog.Cancel

        ColumnLayout {
            width: Math.min(420, (Overlay.overlay ? Overlay.overlay.width : 420) - 32) - 48
            spacing: 10
            Label {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: qsTr("Se hai già registrato l'acquisto come uscita, collegalo: resterà scritto qui. I soldi messi da parte non risulteranno più impegnati.")
            }
            Button {
                Layout.fillWidth: true
                text: qsTr("Scegli l'uscita dell'acquisto")
                highlighted: true
                font.capitalization: Font.MixedCase
                onClicked: {
                    dialogoConcludi.close()
                    dialogoSpese.open()
                }
            }
            Button {
                Layout.fillWidth: true
                text: qsTr("Concludi senza collegare")
                flat: true
                font.capitalization: Font.MixedCase
                onClicked: {
                    pagina.salvadanaio.concludiSenzaAcquisto()
                    dialogoConcludi.close()
                }
            }
        }
    }

    DialogoSpese {
        id: dialogoSpese
        sorgente: pagina.salvadanaio
        titolo: qsTr("Quale uscita è l'acquisto?")
    }

    Dialog {
        id: confermaElimina
        title: qsTr("Eliminare «%1»?").arg(pagina.salvadanaio.nome)
        modal: true
        anchors.centerIn: Overlay.overlay
        width: Math.min(420, (Overlay.overlay ? Overlay.overlay.width : 420) - 32)
        standardButtons: Dialog.Cancel | Dialog.Ok
        Label {
            width: Math.min(420, (Overlay.overlay ? Overlay.overlay.width : 420) - 32) - 48
            wrapMode: Text.WordWrap
            text: qsTr("Il salvadanaio e le sue quote verranno eliminati. I movimenti del conto non cambiano.")
        }
        Component.onCompleted: standardButton(Dialog.Ok).text = qsTr("Elimina")
        onAccepted: {
            pagina.salvadanaio.elimina()
            pagina.chiudi()
        }
    }

    Shortcut {
        sequences: [StandardKey.Cancel]
        onActivated: pagina.chiudi()
    }
}
