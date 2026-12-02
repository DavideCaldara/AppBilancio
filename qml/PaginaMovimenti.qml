import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Home: mese, liquidità disponibile a fine mese, riepilogo e movimenti per giorno.
Page {
    id: pagina

    required property HomeViewModel home
    required property RicorrentiViewModel ricorrenti
    property bool largo: false

    signal apriMovimento(var idMovimento)
    signal nuovoMovimento()
    signal apriRiepilogo()
    signal apriRicorrenti()

    // Sul telefono la barra di ricerca si apre a richiesta; sul desktop è sempre visibile.
    property bool ricercaAperta: false
    readonly property bool mostraFiltri: largo || ricercaAperta || home.filtroAttivo

    DialogoMese {
        id: sceltaMese
        meseIso: pagina.home.meseIso
        onScelto: (dataIso) => pagina.home.mostraMeseDi(dataIso)
    }

    header: ToolBar {
        Material.background: "transparent"
        Material.elevation: 0

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 4
            anchors.rightMargin: 4

            ToolButton {
                text: "‹"
                font.pixelSize: 24
                onClicked: pagina.home.mesePrecedente()
                ToolTip.visible: hovered
                ToolTip.text: qsTr("Mese precedente")
            }
            // Tocco sul mese: scelta rapida di mese e anno.
            ToolButton {
                Layout.fillWidth: true
                text: pagina.home.titoloMese
                font.pixelSize: 18
                font.bold: true
                onClicked: sceltaMese.open()
                ToolTip.visible: hovered
                ToolTip.text: qsTr("Scegli il mese")
            }
            ToolButton {
                visible: !pagina.home.meseDiOggi
                text: qsTr("Oggi")
                onClicked: pagina.home.tornaAOggi()
            }
            ToolButton {
                text: "›"
                font.pixelSize: 24
                onClicked: pagina.home.meseSuccessivo()
                ToolTip.visible: hovered
                ToolTip.text: qsTr("Mese successivo")
            }
            ToolButton {
                visible: !pagina.largo
                text: pagina.mostraFiltri ? qsTr("Chiudi") : qsTr("Cerca")
                onClicked: {
                    if (pagina.mostraFiltri) {
                        pagina.home.azzeraFiltri()
                        pagina.ricercaAperta = false
                    } else {
                        pagina.ricercaAperta = true
                        barraFiltri.attivaRicerca()
                    }
                }
            }
        }
    }

    // La barra dei filtri sta fuori dalla lista: la lista si ricarica a ogni
    // lettera e, se la barra fosse nella sua intestazione, il campo perderebbe il fuoco.
    BarraFiltri {
        id: barraFiltri
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        visible: pagina.mostraFiltri
        height: visible ? implicitHeight : 0
        home: pagina.home
        largo: pagina.largo
    }

    ListView {
        id: lista
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: barraFiltri.bottom
        anchors.bottom: parent.bottom
        model: pagina.home.movimenti
        clip: true
        bottomMargin: 88 // spazio per il pulsante «+»

        header: ColumnLayout {
            width: lista.width
            spacing: 0

            // Avviso delle spese ricorrenti registrate all'apertura o da confermare.
            Pane {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.topMargin: 12
                visible: pagina.ricorrenti.avviso.length > 0 || pagina.ricorrenti.daConfermare.length > 0
                padding: 10
                Material.elevation: 0
                Material.roundedScale: Material.SmallScale
                Material.background: Stile.superficie

                RowLayout {
                    anchors.fill: parent
                    Label {
                        Layout.fillWidth: true
                        text: {
                            const parti = []
                            if (pagina.ricorrenti.avviso.length > 0)
                                parti.push(pagina.ricorrenti.avviso)
                            const n = pagina.ricorrenti.daConfermare.length
                            if (n > 0 && pagina.ricorrenti.avviso.indexOf("confermare") < 0)
                                parti.push(n === 1 ? qsTr("1 scadenza ricorrente da confermare")
                                                   : qsTr("%1 scadenze ricorrenti da confermare").arg(n))
                            return parti.join(" · ")
                        }
                        wrapMode: Text.WordWrap
                    }
                    Button {
                        flat: true
                        text: qsTr("Vedi")
                        font.capitalization: Font.MixedCase
                        onClicked: pagina.apriRicorrenti()
                    }
                    ToolButton {
                        visible: pagina.ricorrenti.avviso.length > 0
                        text: "\u2715"
                        onClicked: pagina.ricorrenti.chiudiAvviso()
                    }
                }
            }

            Label {
                Layout.fillWidth: true
                Layout.margins: 16
                visible: pagina.home.errore.length > 0
                text: pagina.home.errore
                color: Stile.pericolo
                wrapMode: Text.WordWrap
            }

            RiepilogoMese {
                Layout.fillWidth: true
                Layout.margins: 16
                Layout.bottomMargin: 8
                home: pagina.home
                largo: pagina.largo
                onApriRiepilogo: pagina.apriRiepilogo()
            }

            Label {
                Layout.fillWidth: true
                Layout.margins: 32
                visible: pagina.home.numeroMovimenti === 0
                text: pagina.home.filtroAttivo
                      ? qsTr("Nessun movimento corrisponde alla ricerca.")
                      : qsTr("Nessun movimento in questo mese.\nTocca «+» per aggiungerne uno.")
                horizontalAlignment: Text.AlignHCenter
                color: Stile.testoSecondario
                wrapMode: Text.WordWrap
            }
        }

        section.property: "titoloGiorno"
        section.delegate: Label {
            required property string section
            width: lista.width
            leftPadding: 16
            topPadding: 14
            bottomPadding: 4
            text: section
            font.pixelSize: 13
            font.bold: true
            color: Stile.testoSecondario
        }

        delegate: RigaMovimento {
            width: lista.width
            largo: pagina.largo
            onApri: (idMovimento) => pagina.apriMovimento(idMovimento)
            onElimina: (idMovimento) => pagina.home.elimina(idMovimento)
        }

        ScrollIndicator.vertical: ScrollIndicator { }
    }

    RoundButton {
        anchors.right: parent.right
        anchors.bottom: barraAnnulla.visible ? barraAnnulla.top : parent.bottom
        anchors.margins: 20
        width: 64
        height: 64
        text: "+"
        font.pixelSize: 30
        highlighted: true
        Material.elevation: 6
        onClicked: pagina.nuovoMovimento()
        ToolTip.visible: hovered
        ToolTip.text: qsTr("Aggiungi movimento")
    }

    // Barra «Movimento eliminato · Annulla»
    Pane {
        id: barraAnnulla
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 12
        visible: pagina.home.annullabile
        Material.elevation: 4
        Material.background: Stile.scuro ? "#e0e0e0" : "#323232"

        RowLayout {
            anchors.fill: parent
            Label {
                Layout.fillWidth: true
                text: pagina.home.messaggioEliminazione
                wrapMode: Text.WordWrap
                color: Stile.scuro ? "#212121" : "#ffffff"
            }
            Button {
                text: qsTr("Annulla")
                flat: true
                Material.foreground: Stile.scuro ? Material.color(Material.Teal, Material.Shade800) : Material.color(Material.Teal, Material.Shade200)
                onClicked: pagina.home.annullaEliminazione()
            }
        }
    }
}
