pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Riepilogo del mese per gruppo e categoria (sezione 2: «riepilogo mensile»).
Page {
    id: pagina

    required property RiepilogoViewModel riepilogo

    DialogoMese {
        id: sceltaMese
        meseIso: pagina.riepilogo.meseIso
        onScelto: (dataIso) => pagina.riepilogo.mostraMese(dataIso)
    }
    property bool largo: false

    signal chiudi()

    // Gruppo di uscite aperto (torta evidenziata e sue categorie visibili), -1 nessuno.
    property int gruppoAperto: -1

    Connections {
        target: pagina.riepilogo
        function onDatiCambiati() { pagina.gruppoAperto = -1 }
    }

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
                ToolTip.text: qsTr("Torna ai movimenti")
            }
            ToolButton {
                text: "‹"
                font.pixelSize: 24
                onClicked: pagina.riepilogo.mesePrecedente()
            }
            // Tocco sul mese: scelta rapida di mese e anno.
            ToolButton {
                Layout.fillWidth: true
                // Su telefono solo il mese: con il prefisso verrebbe tagliato.
                text: pagina.largo ? qsTr("Riepilogo · %1").arg(pagina.riepilogo.titoloMese) : pagina.riepilogo.titoloMese
                font.pixelSize: 18
                font.bold: true
                onClicked: sceltaMese.open()
                ToolTip.visible: hovered
                ToolTip.text: qsTr("Scegli il mese")
            }
            ToolButton {
                text: "›"
                font.pixelSize: 24
                onClicked: pagina.riepilogo.meseSuccessivo()
            }
        }
    }

    ListView {
        id: lista
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        model: pagina.riepilogo.righe
        clip: true
        bottomMargin: 24

        header: ColumnLayout {
            width: lista.width
            spacing: 8

            Pane {
                Layout.fillWidth: true
                Layout.topMargin: 8
                padding: 16
                Material.elevation: 0
                Material.roundedScale: Material.ExtraLargeScale
                Material.background: Stile.superficie

                GridLayout {
                    anchors.fill: parent
                    columns: 3
                    columnSpacing: 12

                    Label { text: qsTr("Entrate"); color: Stile.testoSecondario; font.pixelSize: 12 }
                    Label { text: qsTr("Uscite effettive"); color: Stile.testoSecondario; font.pixelSize: 12 }
                    Label { text: qsTr("Variazione"); color: Stile.testoSecondario; font.pixelSize: 12 }
                    Label { text: pagina.riepilogo.entrate; color: Stile.entrata; font.bold: true; font.pixelSize: 17 }
                    Label { text: pagina.riepilogo.usciteEffettive; color: Stile.uscita; font.bold: true; font.pixelSize: 17 }
                    Label {
                        text: pagina.riepilogo.variazione
                        font.bold: true
                        font.pixelSize: 17
                        color: pagina.riepilogo.segnoVariazione < 0 ? Stile.uscita
                             : (pagina.riepilogo.segnoVariazione > 0 ? Stile.entrata : Material.foreground)
                    }
                }
            }

            // Grafico a torta delle uscite effettive per gruppo: la vista principale.
            GraficoTorta {
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: 8
                Layout.preferredWidth: Math.min(lista.width, 320)
                Layout.preferredHeight: Math.min(lista.width, 320)
                fette: pagina.riepilogo.fette
                selezionato: pagina.gruppoAperto
                titoloCentro: qsTr("Uscite effettive")
                valoreCentro: pagina.riepilogo.usciteEffettive
                onSceltaFetta: (gruppo) => pagina.gruppoAperto = gruppo
            }

            Label {
                Layout.fillWidth: true
                visible: pagina.riepilogo.fette.length > 0
                text: qsTr("Tocca una fetta o un gruppo per vedere le sue categorie.")
                horizontalAlignment: Text.AlignHCenter
                color: Stile.testoSecondario
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }

            Label {
                Layout.fillWidth: true
                text: pagina.riepilogo.controllo
                color: pagina.riepilogo.controlloOk ? Stile.testoSecondario : Stile.pericolo
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
        }

        delegate: ColumnLayout {
            id: riga
            required property int livello
            required property string nome
            required property string colore
            required property string importo
            required property string percentuale
            required property real frazione
            required property string dettaglio
            required property bool uscita
            required property int gruppo

            // Le categorie delle uscite si vedono solo per il gruppo aperto.
            readonly property bool nascosta: livello === 2 && uscita && gruppo !== pagina.gruppoAperto
            readonly property bool apribile: livello === 1 && uscita
            readonly property bool aperta: apribile && gruppo === pagina.gruppoAperto

            width: lista.width
            height: nascosta ? 0 : implicitHeight
            visible: !nascosta
            spacing: 2

            TapHandler {
                enabled: riga.apribile
                onTapped: pagina.gruppoAperto = riga.aperta ? -1 : riga.gruppo
            }

            Item { Layout.preferredHeight: riga.livello === 0 ? 14 : (riga.livello === 1 ? 6 : 0) }

            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: riga.livello === 2 ? 22 : 0
                spacing: 8

                Rectangle {
                    visible: riga.livello === 1
                    implicitWidth: 10
                    implicitHeight: 10
                    radius: 5
                    color: riga.colore.length > 0 ? riga.colore : Stile.testoSecondario
                }
                // Freccia disegnata: i simboli ▾/▸ mancano nel font di Android.
                Icona {
                    visible: riga.apribile
                    Layout.preferredWidth: 14
                    Layout.preferredHeight: 14
                    nome: "giu"
                    rotation: riga.aperta ? 0 : -90
                }
                Label {
                    Layout.fillWidth: true
                    text: riga.nome
                    font.bold: riga.livello < 2
                    font.pixelSize: riga.livello === 0 ? 17 : (riga.livello === 1 ? 15 : 14)
                    elide: Text.ElideRight
                }
                Label {
                    visible: riga.percentuale.length > 0
                    text: riga.percentuale
                    color: Stile.testoSecondario
                    font.pixelSize: 12
                }
                Label {
                    Layout.preferredWidth: pagina.largo ? 120 : 96
                    horizontalAlignment: Text.AlignRight
                    text: riga.importo
                    font.bold: riga.livello < 2
                    color: riga.livello === 0 ? (riga.uscita ? Stile.uscita : Stile.entrata) : Material.foreground
                }
            }

            // Barra proporzionale al peso del gruppo sul totale della sezione.
            Rectangle {
                visible: riga.livello === 1
                Layout.fillWidth: true
                Layout.preferredHeight: 6
                radius: 3
                color: Stile.separatore

                Rectangle {
                    // Cresce da zero quando la barra compare.
                    property real crescita // parte da 0
                    NumberAnimation on crescita { from: 0; to: 1; duration: 500; easing.type: Easing.OutCubic }
                    width: parent.width * riga.frazione * crescita
                    height: parent.height
                    radius: 3
                    color: riga.colore.length > 0 ? riga.colore : Stile.testoSecondario
                }
            }

            Label {
                visible: riga.livello === 2 && riga.dettaglio.length > 0
                Layout.leftMargin: 22
                text: riga.dettaglio
                color: Stile.testoSecondario
                font.pixelSize: 12
            }
        }

        Label {
            anchors.centerIn: parent
            visible: lista.count <= 2
            text: qsTr("Nessuna entrata o uscita in questo mese.")
            color: Stile.testoSecondario
        }

        ScrollIndicator.vertical: ScrollIndicator { }
    }

    Shortcut {
        sequences: [StandardKey.Cancel]
        onActivated: pagina.chiudi()
    }
}
