pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Scelta della spesa che un'entrata rimborsa: uscite degli ultimi sei mesi, con ricerca.
Dialog {
    id: dialogo

    required property ModuloMovimentoViewModel modulo

    title: qsTr("Quale spesa rimborsa?")
    modal: true
    standardButtons: Dialog.Cancel
    anchors.centerIn: Overlay.overlay
    width: Math.min(480, (Overlay.overlay ? Overlay.overlay.width : 480) - 24)
    height: Math.min(560, (Overlay.overlay ? Overlay.overlay.height : 560) - 48)

    onAboutToShow: {
        ricerca.text = ""
        modulo.cercaSpese("")
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 8

        CampoTesto {
            id: ricerca
            Layout.fillWidth: true
            placeholderText: qsTr("Cerca per descrizione")
            onTextEdited: dialogo.modulo.cercaSpese(text)
        }

        ListView {
            id: elenco
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: dialogo.modulo.spese

            delegate: ItemDelegate {
                id: voce
                required property var idSpesa
                required property string descrizione
                required property string dataSpesa
                required property string importo
                required property string rimborsato

                width: elenco.width
                onClicked: {
                    dialogo.modulo.collegaSpesa(idSpesa)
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
