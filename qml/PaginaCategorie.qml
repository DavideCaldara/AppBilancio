pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Gestione delle categorie (sezione 7): gruppi e categorie di uscita o di
// entrata; una categoria usata da movimenti o regole si archivia, non si elimina.
Page {
    id: pagina

    required property CategorieViewModel categorie
    property bool largo: false

    signal chiudi()

    Component.onCompleted: categorie.aggiorna()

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
                text: qsTr("Categorie")
                font.pixelSize: 18
                font.bold: true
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
            spacing: 12

            SceltaSegmentata {
                Layout.fillWidth: true
                Layout.topMargin: 8
                etichette: [qsTr("Uscite"), qsTr("Entrate")]
                indice: pagina.categorie.entrate ? 1 : 0
                onScelto: (i) => pagina.categorie.entrate = (i === 1)
            }

            Switch {
                visible: pagina.categorie.archiviate > 0
                text: qsTr("Mostra le archiviate (%1)").arg(pagina.categorie.archiviate)
                checked: pagina.categorie.mostraArchiviate
                onToggled: pagina.categorie.mostraArchiviate = checked
            }

            // Errore dell'ultima azione (nome doppio, categoria in uso…).
            Rectangle {
                Layout.fillWidth: true
                visible: pagina.categorie.esito.length > 0
                implicitHeight: testoEsito.implicitHeight + 24
                radius: Stile.raggioCampo
                color: Qt.alpha(Stile.pericolo, Stile.scuro ? 0.25 : 0.12)
                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 14
                    anchors.rightMargin: 4
                    Label {
                        id: testoEsito
                        Layout.fillWidth: true
                        text: pagina.categorie.esito
                        wrapMode: Text.WordWrap
                        color: Stile.pericolo
                    }
                    ToolButton {
                        text: "✕"
                        onClicked: pagina.categorie.azzeraEsito()
                    }
                }
            }

            Repeater {
                model: pagina.categorie.gruppi

                delegate: Rectangle {
                    id: riquadroGruppo
                    required property var modelData
                    readonly property var gruppo: modelData

                    Layout.fillWidth: true
                    implicitHeight: contenutoGruppo.implicitHeight + 20
                    radius: Stile.raggioRiquadro
                    color: Stile.superficie

                    ColumnLayout {
                        id: contenutoGruppo
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.margins: 10
                        anchors.leftMargin: 16
                        spacing: 0

                        // Intestazione del gruppo: colore, nome, menu.
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 10
                            Rectangle {
                                implicitWidth: 14
                                implicitHeight: 14
                                radius: 7
                                color: riquadroGruppo.gruppo.colore.length > 0 ? riquadroGruppo.gruppo.colore : Stile.testoSecondario
                                opacity: riquadroGruppo.gruppo.archiviata ? 0.5 : 1
                            }
                            Label {
                                Layout.fillWidth: true
                                text: riquadroGruppo.gruppo.nome
                                      + (riquadroGruppo.gruppo.archiviata ? "  · " + qsTr("archiviato") : "")
                                font.pixelSize: 16
                                font.bold: true
                                elide: Text.ElideRight
                                opacity: riquadroGruppo.gruppo.archiviata ? 0.6 : 1
                            }
                            ToolButton {
                                text: "⋮"
                                font.pixelSize: 20
                                onClicked: pagina.apriMenu(this, riquadroGruppo.gruppo, true, riquadroGruppo.gruppo)
                            }
                        }

                        // Categorie del gruppo.
                        Repeater {
                            model: riquadroGruppo.gruppo.categorie
                            delegate: RowLayout {
                                id: rigaCategoria
                                required property var modelData
                                Layout.fillWidth: true
                                Layout.leftMargin: 20
                                spacing: 10
                                IconaCategoria {
                                    Layout.preferredWidth: 30
                                    Layout.preferredHeight: 30
                                    categoria: rigaCategoria.modelData.nome
                                    colore: riquadroGruppo.gruppo.colore
                                    icona: rigaCategoria.modelData.icona
                                    opacity: rigaCategoria.modelData.archiviata ? 0.5 : 1
                                }
                                Label {
                                    Layout.fillWidth: true
                                    text: rigaCategoria.modelData.nome
                                          + (rigaCategoria.modelData.archiviata ? "  · " + qsTr("archiviata") : "")
                                    elide: Text.ElideRight
                                    opacity: rigaCategoria.modelData.archiviata ? 0.6 : 1
                                }
                                ToolButton {
                                    text: "⋮"
                                    font.pixelSize: 18
                                    onClicked: pagina.apriMenu(this, rigaCategoria.modelData, false, riquadroGruppo.gruppo)
                                }
                            }
                        }

                        Button {
                            Layout.leftMargin: 12
                            flat: true
                            text: qsTr("+ Aggiungi categoria")
                            font.capitalization: Font.MixedCase
                            onClicked: dialogoNome.nuovaCategoria(riquadroGruppo.gruppo)
                        }
                    }
                }
            }

            Button {
                Layout.alignment: Qt.AlignHCenter
                Layout.bottomMargin: 24
                text: qsTr("+ Nuovo gruppo")
                highlighted: true
                font.capitalization: Font.MixedCase
                onClicked: dialogoNome.nuovoGruppo()
            }
        }
    }

    // --- Menu delle azioni -------------------------------------------------------

    property var voceMenu: null
    property bool menuDiGruppo: false
    property var gruppoDelMenu: null   // il gruppo della categoria (per il colore delle icone)

    function apriMenu(pulsante, voce, diGruppo, gruppo) {
        voceMenu = voce
        menuDiGruppo = diGruppo
        gruppoDelMenu = gruppo
        menuAzioni.popup(pulsante, 0, pulsante.height)
    }

    Menu {
        id: menuAzioni
        MenuItem {
            text: qsTr("Rinomina")
            onTriggered: dialogoNome.rinomina(pagina.voceMenu)
        }
        MenuItem {
            text: qsTr("Cambia colore")
            visible: pagina.menuDiGruppo
            height: visible ? implicitHeight : 0
            onTriggered: dialogoColore.apri(pagina.voceMenu)
        }
        MenuItem {
            text: qsTr("Cambia icona")
            visible: !pagina.menuDiGruppo
            height: visible ? implicitHeight : 0
            onTriggered: dialogoIcona.apri(pagina.voceMenu, pagina.gruppoDelMenu)
        }
        MenuItem {
            text: qsTr("Sposta su")
            onTriggered: pagina.categorie.sposta(pagina.voceMenu.id, -1)
        }
        MenuItem {
            text: qsTr("Sposta giù")
            onTriggered: pagina.categorie.sposta(pagina.voceMenu.id, 1)
        }
        MenuItem {
            text: pagina.voceMenu && pagina.voceMenu.archiviata ? qsTr("Ripristina") : qsTr("Archivia")
            onTriggered: pagina.categorie.archivia(pagina.voceMenu.id, !pagina.voceMenu.archiviata)
        }
        MenuItem {
            text: qsTr("Elimina")
            onTriggered: confermaElimina.apri(pagina.voceMenu, pagina.menuDiGruppo)
        }
    }

    // --- Nome (nuovo gruppo, nuova categoria, rinomina) ----------------------------

    Dialog {
        id: dialogoNome

        property string modo: ""      // "gruppo", "categoria", "rinomina"
        property var bersaglio: null  // gruppo o voce interessati
        property string colore: ""
        property string icona: ""
        property string coloreGruppo: ""

        function nuovoGruppo() {
            pagina.categorie.azzeraEsito()
            modo = "gruppo"; bersaglio = null
            colore = pagina.categorie.coloriProposti[0]
            title = pagina.categorie.entrate ? qsTr("Nuovo gruppo di entrate") : qsTr("Nuovo gruppo di uscite")
            campoNome.text = ""
            open()
        }
        function nuovaCategoria(gruppo) {
            pagina.categorie.azzeraEsito()
            modo = "categoria"; bersaglio = gruppo
            icona = ""
            coloreGruppo = gruppo.colore
            title = qsTr("Nuova categoria in «%1»").arg(gruppo.nome)
            campoNome.text = ""
            open()
        }
        function rinomina(voce) {
            pagina.categorie.azzeraEsito()
            modo = "rinomina"; bersaglio = voce
            title = qsTr("Rinomina «%1»").arg(voce.nome)
            campoNome.text = voce.nome
            open()
        }

        modal: true
        anchors.centerIn: Overlay.overlay
        width: Math.min(420, (Overlay.overlay ? Overlay.overlay.width : 420) - 32)
        standardButtons: Dialog.Cancel | Dialog.Ok
        onOpened: { campoNome.forceActiveFocus(); campoNome.selectAll() }

        ColumnLayout {
            width: Math.min(420, (Overlay.overlay ? Overlay.overlay.width : 420) - 32) - 48
            spacing: 12
            CampoTesto {
                id: campoNome
                Layout.fillWidth: true
                placeholderText: qsTr("Nome")
                onAccepted: dialogoNome.accept()
            }
            Label {
                visible: dialogoNome.modo === "gruppo"
                text: qsTr("Colore")
                color: Stile.testoSecondario
            }
            TavolozzaColori {
                visible: dialogoNome.modo === "gruppo"
                Layout.fillWidth: true
                scelto: dialogoNome.colore
                onScelta: (c) => dialogoNome.colore = c
            }
            Label {
                visible: dialogoNome.modo === "categoria"
                text: qsTr("Icona (facoltativa)")
                color: Stile.testoSecondario
            }
            SceltaIcona {
                visible: dialogoNome.modo === "categoria"
                Layout.fillWidth: true
                Layout.preferredHeight: 156
                colore: dialogoNome.coloreGruppo
                scelta: dialogoNome.icona
                onSceltaFatta: (i) => dialogoNome.icona = i
            }
            Label {
                Layout.fillWidth: true
                visible: text.length > 0
                text: pagina.categorie.esito
                color: Stile.pericolo
                wrapMode: Text.WordWrap
            }
        }

        // Il dialogo resta aperto se il nome non va bene (l'errore compare sotto).
        onAccepted: {
            let fatto = false
            if (modo === "gruppo")
                fatto = pagina.categorie.aggiungiGruppo(campoNome.text, colore)
            else if (modo === "categoria")
                fatto = pagina.categorie.aggiungiCategoria(bersaglio.id, campoNome.text, icona)
            else
                fatto = pagina.categorie.rinomina(bersaglio.id, campoNome.text)
            // Riaperto dopo la chiusura in corso, con il nome e l'errore da correggere.
            if (!fatto)
                Qt.callLater(dialogoNome.open)
        }
        onRejected: pagina.categorie.azzeraEsito()
    }

    // --- Colore di un gruppo ------------------------------------------------------

    Dialog {
        id: dialogoColore
        property var gruppo: null
        function apri(g) {
            gruppo = g
            title = qsTr("Colore di «%1»").arg(g.nome)
            open()
        }
        modal: true
        anchors.centerIn: Overlay.overlay
        width: Math.min(420, (Overlay.overlay ? Overlay.overlay.width : 420) - 32)
        standardButtons: Dialog.Cancel

        TavolozzaColori {
            width: Math.min(420, (Overlay.overlay ? Overlay.overlay.width : 420) - 32) - 48
            scelto: dialogoColore.gruppo ? dialogoColore.gruppo.colore : ""
            onScelta: (c) => {
                pagina.categorie.impostaColore(dialogoColore.gruppo.id, c)
                dialogoColore.close()
            }
        }
    }

    // --- Icona di una categoria ---------------------------------------------------

    Dialog {
        id: dialogoIcona
        property var categoria: null
        property string coloreGruppo: ""
        function apri(c, gruppo) {
            categoria = c
            coloreGruppo = gruppo ? gruppo.colore : ""
            title = qsTr("Icona di «%1»").arg(c.nome)
            open()
        }
        modal: true
        anchors.centerIn: Overlay.overlay
        width: Math.min(420, (Overlay.overlay ? Overlay.overlay.width : 420) - 32)
        standardButtons: Dialog.Cancel

        SceltaIcona {
            implicitWidth: Math.min(420, (Overlay.overlay ? Overlay.overlay.width : 420) - 32) - 48
            implicitHeight: Math.min(360, (Overlay.overlay ? Overlay.overlay.height : 600) - 240)
            colore: dialogoIcona.coloreGruppo
            scelta: dialogoIcona.categoria ? dialogoIcona.categoria.icona : ""
            onSceltaFatta: (i) => {
                pagina.categorie.impostaIcona(dialogoIcona.categoria.id, i)
                dialogoIcona.close()
            }
        }
    }

    // --- Conferma dell'eliminazione ----------------------------------------------

    Dialog {
        id: confermaElimina
        property var voce: null
        property bool diGruppo: false
        function apri(v, g) {
            voce = v
            diGruppo = g
            title = qsTr("Eliminare «%1»?").arg(v.nome)
            open()
        }
        modal: true
        anchors.centerIn: Overlay.overlay
        width: Math.min(420, (Overlay.overlay ? Overlay.overlay.width : 420) - 32)
        standardButtons: Dialog.Cancel | Dialog.Ok

        Label {
            width: Math.min(420, (Overlay.overlay ? Overlay.overlay.width : 420) - 32) - 48
            wrapMode: Text.WordWrap
            text: !confermaElimina.voce ? ""
                  : confermaElimina.voce.inUso
                    ? (confermaElimina.diGruppo
                       ? qsTr("Alcune categorie di questo gruppo sono usate da movimenti o regole: non si può eliminare. Puoi archiviarlo, così non compare più nelle scelte ma i movimenti restano.")
                       : qsTr("Questa categoria è usata da movimenti o regole: non si può eliminare. Puoi archiviarla, così non compare più nelle scelte ma i movimenti restano."))
                    : (confermaElimina.diGruppo
                       ? qsTr("Il gruppo e le sue categorie verranno eliminati.")
                       : qsTr("La categoria verrà eliminata."))
        }
        Component.onCompleted: standardButton(Dialog.Ok).text = qsTr("Elimina")
        onAboutToShow: standardButton(Dialog.Ok).visible = !voce.inUso
        onAccepted: pagina.categorie.elimina(voce.id)
    }

    // Icone a disposizione delle categorie, in una griglia che scorre; «nessuna»
    // lascia l'iniziale del nome.
    component SceltaIcona: GridView {
        id: griglia
        property string colore
        property string scelta
        signal sceltaFatta(string icona)

        // Una GridView non ha una misura naturale: senza, il dialogo la conterebbe a zero.
        implicitWidth: 300
        implicitHeight: 260
        clip: true
        cellWidth: 52
        cellHeight: 52
        model: [""].concat(pagina.categorie.iconeDisponibili)
        ScrollIndicator.vertical: ScrollIndicator { }

        delegate: AbstractButton {
            id: casella
            required property string modelData
            width: 48
            height: 48
            onClicked: griglia.sceltaFatta(modelData)
            ToolTip.visible: hovered && modelData.length === 0
            ToolTip.text: qsTr("Nessuna icona")
            background: Rectangle {
                radius: width / 2
                color: "transparent"
                border.width: casella.modelData === griglia.scelta ? 2 : 0
                border.color: Stile.accento
            }
            contentItem: Item {
                IconaCategoria {
                    anchors.centerIn: parent
                    width: 38
                    height: 38
                    categoria: casella.modelData.length === 0 ? "—" : ""
                    colore: griglia.colore
                    icona: casella.modelData
                }
            }
        }
    }

    // Tavolozza dei colori proposti, a pallini, più un colore personalizzato
    // scelto con tinta e luminosità o scrivendo il codice «#rrggbb».
    component TavolozzaColori: ColumnLayout {
        id: tavolozza
        property string scelto
        signal scelta(string colore)
        property bool personalizzato: false
        readonly property bool sceltoProposto: pagina.categorie.coloriProposti.some(c => c.toLowerCase() === scelto.toLowerCase())
        spacing: 10

        Flow {
            Layout.fillWidth: true
            spacing: 10
            Repeater {
                model: pagina.categorie.coloriProposti
                delegate: AbstractButton {
                    id: pallino
                    required property string modelData
                    width: 36
                    height: 36
                    onClicked: tavolozza.scelta(modelData)
                    background: Rectangle {
                        radius: width / 2
                        color: pallino.modelData
                        border.width: pallino.modelData.toLowerCase() === tavolozza.scelto.toLowerCase() ? 3 : 0
                        border.color: Material.foreground
                    }
                }
            }
            // Colore personalizzato: apre tinta e luminosità.
            AbstractButton {
                id: altro
                width: 36
                height: 36
                onClicked: tavolozza.personalizzato = !tavolozza.personalizzato
                ToolTip.visible: hovered
                ToolTip.text: qsTr("Colore personalizzato")
                background: Rectangle {
                    radius: width / 2
                    color: !tavolozza.sceltoProposto && tavolozza.scelto.length > 0 ? tavolozza.scelto : Stile.tenue
                    border.width: !tavolozza.sceltoProposto && tavolozza.scelto.length > 0 ? 3 : 1
                    border.color: !tavolozza.sceltoProposto && tavolozza.scelto.length > 0 ? Material.foreground : Stile.separatore
                }
                contentItem: Item {
                    Icona {
                        anchors.centerIn: parent
                        visible: tavolozza.sceltoProposto || tavolozza.scelto.length === 0
                        width: 18
                        height: 18
                        nome: "piu"
                    }
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            visible: tavolozza.personalizzato
            spacing: 4

            property real tinta: 0.45
            property real luce: 0.45
            readonly property color colore: Qt.hsla(tinta, 0.75, luce, 1)
            id: libero

            Label { text: qsTr("Tinta"); color: Stile.testoSecondario; font.pixelSize: 12 }
            Slider {
                id: cursoreTinta
                Layout.fillWidth: true
                from: 0; to: 0.999
                value: libero.tinta
                onMoved: libero.tinta = value
                // Barra con tutte le tinte.
                background: Rectangle {
                    x: cursoreTinta.leftPadding
                    y: cursoreTinta.topPadding + cursoreTinta.availableHeight / 2 - height / 2
                    width: cursoreTinta.availableWidth
                    height: 8
                    radius: 4
                    gradient: Gradient {
                        orientation: Gradient.Horizontal
                        GradientStop { position: 0.0; color: Qt.hsla(0.0, 0.75, 0.5, 1) }
                        GradientStop { position: 0.17; color: Qt.hsla(0.17, 0.75, 0.5, 1) }
                        GradientStop { position: 0.33; color: Qt.hsla(0.33, 0.75, 0.5, 1) }
                        GradientStop { position: 0.5; color: Qt.hsla(0.5, 0.75, 0.5, 1) }
                        GradientStop { position: 0.67; color: Qt.hsla(0.67, 0.75, 0.5, 1) }
                        GradientStop { position: 0.83; color: Qt.hsla(0.83, 0.75, 0.5, 1) }
                        GradientStop { position: 1.0; color: Qt.hsla(0.999, 0.75, 0.5, 1) }
                    }
                }
            }
            Label { text: qsTr("Luminosità"); color: Stile.testoSecondario; font.pixelSize: 12 }
            Slider {
                Layout.fillWidth: true
                from: 0.2; to: 0.75
                value: libero.luce
                onMoved: libero.luce = value
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                Rectangle {
                    implicitWidth: 36
                    implicitHeight: 36
                    radius: 18
                    color: libero.colore
                }
                CampoTesto {
                    id: codice
                    Layout.fillWidth: true
                    placeholderText: qsTr("Codice #rrggbb")
                    text: libero.colore.toString()
                    inputMethodHints: Qt.ImhNoPredictiveText
                }
                Button {
                    text: qsTr("Usa")
                    highlighted: true
                    onClicked: {
                        const testo = codice.text.trim()
                        tavolozza.scelta(/^#[0-9a-fA-F]{6}$/.test(testo) ? testo.toLowerCase() : libero.colore.toString())
                    }
                }
            }
        }
    }
}
