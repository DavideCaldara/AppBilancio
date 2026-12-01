import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Impostazioni: per ora solo informazioni sul database e strumenti di sviluppo.
// Categorie, conti, riconciliazione e backup arrivano nelle tappe successive.
Page {
    id: pagina

    required property StatoViewModel stato

    signal apriRiconciliazione()

    onVisibleChanged: if (visible) stato.aggiorna()

    ScrollView {
        id: scorrimento
        anchors.fill: parent
        contentWidth: availableWidth

        ColumnLayout {
            width: Math.min(scorrimento.availableWidth, 720)
            spacing: 16

            Label {
                Layout.margins: 16
                Layout.bottomMargin: 0
                text: qsTr("Impostazioni")
                font.pixelSize: 22
                font.bold: true
            }

            GroupBox {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                title: qsTr("Riconciliazione")

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Confronta il saldo calcolato dall'app con quello reale della banca e trova le differenze.")
                        wrapMode: Text.WordWrap
                        color: Stile.testoSecondario
                    }
                    Button {
                        text: qsTr("Riconcilia con la banca")
                        highlighted: true
                        onClicked: pagina.apriRiconciliazione()
                    }
                }
            }

            GroupBox {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                title: qsTr("Database")

                GridLayout {
                    anchors.fill: parent
                    columns: 2
                    columnSpacing: 12
                    rowSpacing: 6

                    Label { text: qsTr("Percorso"); color: Stile.testoSecondario }
                    Label { Layout.fillWidth: true; text: pagina.stato.percorsoDatabase; wrapMode: Text.WrapAnywhere }
                    Label { text: qsTr("Versione schema"); color: Stile.testoSecondario }
                    Label { Layout.fillWidth: true; text: pagina.stato.versioneSchema }
                    Label { text: qsTr("Conti"); color: Stile.testoSecondario }
                    Label { Layout.fillWidth: true; text: pagina.stato.conti; wrapMode: Text.WordWrap }
                    Label { text: qsTr("Categorie"); color: Stile.testoSecondario }
                    Label { Layout.fillWidth: true; text: pagina.stato.riepilogoCategorie; wrapMode: Text.WordWrap }
                }
            }

            GroupBox {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                title: qsTr("Dati di esempio")

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Riempie il database con sei mesi di movimenti inventati, per provare l'app. Si può fare solo finché il database non contiene movimenti.")
                        wrapMode: Text.WordWrap
                        color: Stile.testoSecondario
                    }
                    Button {
                        text: qsTr("Carica dati di esempio")
                        enabled: pagina.stato.datiEsempioDisponibili
                        onClicked: pagina.stato.generaDatiEsempio()
                    }
                    Label {
                        Layout.fillWidth: true
                        visible: text.length > 0
                        text: pagina.stato.esitoDatiEsempio
                        wrapMode: Text.WordWrap
                    }
                }
            }

            GroupBox {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                title: qsTr("Prova dei calcoli")

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Verifica saldi e riepiloghi su un database temporaneo con dati inventati. Il database dell'app non viene toccato.")
                        wrapMode: Text.WordWrap
                        color: Stile.testoSecondario
                    }
                    Button {
                        text: qsTr("Esegui la prova")
                        onClicked: pagina.stato.eseguiProvaCalcoli()
                    }
                    ScrollView {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 420
                        visible: pagina.stato.resocontoProva.length > 0
                        TextArea {
                            readOnly: true
                            selectByMouse: true
                            wrapMode: TextEdit.NoWrap
                            font.family: Qt.platform.os === "windows" ? "Consolas" : "monospace"
                            font.pixelSize: 12
                            text: pagina.stato.resocontoProva
                        }
                    }
                }
            }

            Label {
                Layout.margins: 16
                Layout.fillWidth: true
                text: qsTr("Gestione di categorie e conti, backup ed export arriveranno nelle prossime tappe.")
                color: Stile.testoSecondario
                wrapMode: Text.WordWrap
            }
        }
    }
}
