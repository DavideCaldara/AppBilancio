pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Scelta di un'uscita degli ultimi sei mesi, con ricerca: la spesa che un'entrata
// rimborsa o l'acquisto che conclude un salvadanaio. La sorgente è il viewmodel
// che offre spese, cercaSpese(testo) e collegaSpesa(id).
Dialog {
    id: dialogo

    required property var sorgente
    property string titolo: qsTr("Quale spesa rimborsa?")

    title: titolo
    modal: true
    standardButtons: Dialog.Cancel
    anchors.centerIn: Overlay.overlay
    width: Math.min(480, (Overlay.overlay ? Overlay.overlay.width : 480) - 24)
    height: Math.min(560, (Overlay.overlay ? Overlay.overlay.height : 560) - 48)

    onAboutToShow: {
        ricerca.text = ""
        sorgente.cercaSpese("")
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 8

        CampoTesto {
            id: ricerca
            Layout.fillWidth: true
            placeholderText: qsTr("Cerca per descrizione")
            onTextEdited: dialogo.sorgente.cercaSpese(text)
        }

        ListView {
            id: elenco
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: dialogo.sorgente.spese

            delegate: ItemDelegate {
                id: voce
                required property var idSpesa
                required property string descrizione
                required property string dataSpesa
                required property string importo
                required property string rimborsato

                width: elenco.width
                onClicked: {
                    dialogo.sorgente.collegaSpesa(idSpesa)
                    dialogo.close()
                }

                contentItem: RowLayout {
                    spacing: 8
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 0
                        Label {
                            Layout.fillWidth: true
                            text: voce.descrizione
                            elide: Text.ElideRight
                        }
                        Label {
                            Layout.fillWidth: true
                            text: voce.rimborsato.length > 0 ? voce.dataSpesa + " · " + voce.rimborsato : voce.dataSpesa
                            elide: Text.ElideRight
                            font.pixelSize: 12
                            color: Stile.testoSecondario
                        }
                    }
                    Label {
                        text: voce.importo
                        font.bold: true
                        color: Stile.uscita
                    }
                }
            }

            Label {
                anchors.centerIn: parent
                visible: elenco.count === 0
                text: qsTr("Nessuna spesa trovata negli ultimi sei mesi.")
                color: Stile.testoSecondario
            }

            ScrollIndicator.vertical: ScrollIndicator { }
        }
    }
}
