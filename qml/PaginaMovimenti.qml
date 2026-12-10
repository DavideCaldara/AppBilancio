pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Home: mese, liquidità disponibile a fine mese, riepilogo e movimenti per giorno.
Page {
    id: pagina

    required property HomeViewModel home
    required property RicorrentiViewModel ricorrenti
    required property StatoViewModel stato
    required property BackupAutomaticoViewModel backupAutomatico
    property bool largo: false

    signal apriMovimento(var idMovimento)
    signal nuovoMovimento()
    signal apriRiepilogo()
    signal apriRicorrenti()
    signal apriBackup()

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

    // La barra dei filtri sta fuori dalla lista: la lista si ricarica mentre
    // si cerca e, se la barra fosse nella sua intestazione, il campo perderebbe il fuoco.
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

        // Se l'intestazione cambia altezza (riquadro a 2 o 4 colonne, avviso delle
        // ricorrenti che compare o si chiude) la lista in cima resta in cima:
        // la ListView sposterebbe l'origine lasciando ferma la posizione.
        property bool inCima: true
        onContentYChanged: inCima = contentY <= originY + 1
        onOriginYChanged: if (inCima) contentY = originY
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
                Material.roundedScale: Material.LargeScale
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
                    PulsanteIcona {
                        visible: pagina.ricorrenti.avviso.length > 0
                        nomeIcona: "chiudi"
                        aiuto: qsTr("Chiudi")
                        onClicked: pagina.ricorrenti.chiudiAvviso()
                    }
                }
            }

            // Promemoria di backup.
            Pane {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.topMargin: 12
                visible: pagina.stato.promemoriaBackup
                padding: 10
                Material.elevation: 0
                Material.roundedScale: Material.LargeScale
                Material.background: Stile.superficie

                RowLayout {
                    anchors.fill: parent
                    Label {
                        Layout.fillWidth: true
                        Layout.leftMargin: 4
                        text: pagina.stato.testoPromemoriaBackup
                        wrapMode: Text.WordWrap
                    }
                    Button {
                        flat: true
                        text: qsTr("Backup")
                        font.capitalization: Font.MixedCase
                        onClicked: pagina.apriBackup()
                    }
                    // «Più tardi» e non una ✕: sul telefono il tooltip non si vede
                    // e la ✕ sembrerebbe chiudere il promemoria per sempre.
                    Button {
                        flat: true
                        text: qsTr("Più tardi")
                        font.capitalization: Font.MixedCase
                        onClicked: pagina.stato.rimandaPromemoriaBackup()
                    }
                }
            }

            // Backup automatico non riuscito.
            Pane {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.topMargin: 12
                visible: pagina.backupAutomatico.attivo && pagina.backupAutomatico.errore.length > 0
                padding: 10
                Material.elevation: 0
                Material.roundedScale: Material.LargeScale
                Material.background: Stile.superficie

                RowLayout {
                    anchors.fill: parent
                    Label {
                        Layout.fillWidth: true
                        Layout.leftMargin: 4
                        text: pagina.backupAutomatico.errore
                        color: Stile.pericolo
                        wrapMode: Text.WordWrap
                    }
                    Button {
                        flat: true
                        text: qsTr("Controlla")
                        font.capitalization: Font.MixedCase
                        onClicked: pagina.apriBackup()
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
            leftPadding: 28
            topPadding: 16
            bottomPadding: 8
            text: section
            font.pixelSize: 13
            font.bold: true
            color: Stile.testoSecondario
        }

        // I movimenti di un giorno formano un unico riquadro, rientrato dai bordi.
        delegate: RigaMovimento {
            width: lista.width
            rientro: 16
            largo: pagina.largo
            primoDelGiorno: ListView.previousSection !== ListView.section
            ultimoDelGiorno: ListView.nextSection !== ListView.section
            onApri: (idMovimento) => pagina.apriMovimento(idMovimento)
        }

        ScrollIndicator.vertical: ScrollIndicator { }
    }

    // Pulsante «+»: quadrato morbido d'accento tenue.
    RoundButton {
        id: pulsanteAggiungi
        anchors.right: parent.right
        anchors.bottom: barraAnnulla.visible ? barraAnnulla.top : parent.bottom
        anchors.margins: 20
        width: 60
        height: 60
        Material.elevation: 2
        background: Rectangle {
            radius: 20
            color: pulsanteAggiungi.pressed ? Qt.darker(Stile.accentoTenue, Stile.scuro ? 0.8 : 1.08) : Stile.accentoTenue
        }
        contentItem: Item {
            Icona {
                anchors.centerIn: parent
                width: 28
                height: 28
                nome: "piu"
                colore: Stile.accento
                spessore: 2.4
            }
        }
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
        Material.roundedScale: Material.LargeScale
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
