import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Dialogs
import QtQuick.Layouts

// Impostazioni: stato del database, riconciliazione, backup e strumenti di sviluppo.
Page {
    id: pagina

    required property StatoViewModel stato
    property url backupSelezionato: ""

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
                title: qsTr("Esporta movimenti")

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Esporta tutti i movimenti attivi in CSV UTF-8, con conti, categorie, descrizioni e importi in euro.")
                        wrapMode: Text.WordWrap
                        color: Stile.testoSecondario
                    }
                    Button {
                        visible: Qt.platform.os !== "android"
                        text: qsTr("Esporta CSV")
                        onClicked: selettoreCsv.open()
                    }
                    Label {
                        Layout.fillWidth: true
                        visible: text.length > 0
                        text: pagina.stato.esitoEsportazioneCsv
                        wrapMode: Text.WordWrap
                    }
                    Label {
                        Layout.fillWidth: true
                        visible: Qt.platform.os === "android"
                        text: qsTr("La condivisione del CSV su Android sarà aggiunta nella prossima sotto-tappa.")
                        wrapMode: Text.WordWrap
                        color: Stile.testoSecondario
                    }
                }
            }

            GroupBox {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                title: qsTr("Backup database")

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Salva una copia coerente del database. Se il file esiste già, viene sostituito solo dopo aver creato correttamente il nuovo backup.")
                        wrapMode: Text.WordWrap
                        color: Stile.testoSecondario
                    }
                    Button {
                        visible: Qt.platform.os !== "android"
                        text: qsTr("Crea backup")
                        highlighted: true
                        onClicked: selettoreBackup.open()
                    }
                    Label {
                        Layout.fillWidth: true
                        visible: Qt.platform.os === "android"
                        text: qsTr("La creazione e la condivisione del backup su Android saranno aggiunte nella prossima sotto-tappa.")
                        wrapMode: Text.WordWrap
                        color: Stile.testoSecondario
                    }
                    Label {
                        Layout.fillWidth: true
                        visible: text.length > 0
                        text: pagina.stato.esitoBackup
                        wrapMode: Text.WordWrap
                    }
                    Button {
                        visible: Qt.platform.os !== "android"
                        text: qsTr("Ripristina da backup")
                        onClicked: selettoreRipristino.open()
                    }
                    Label {
                        Layout.fillWidth: true
                        visible: text.length > 0
                        text: pagina.stato.esitoRipristino
                        wrapMode: Text.WordWrap
                    }
                    Button {
                        visible: pagina.stato.ripristinoPronto
                        text: qsTr("Chiudi l'app e applica il ripristino")
                        onClicked: Qt.quit()
                    }
                    Label {
                        Layout.fillWidth: true
                        visible: Qt.platform.os === "android"
                        text: qsTr("La selezione e il ripristino dei backup su Android saranno aggiunti con la condivisione file.")
                        wrapMode: Text.WordWrap
                        color: Stile.testoSecondario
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
                text: qsTr("Gestione delle categorie e condivisione dei file su Android arriveranno nelle prossime sotto-tappe.")
                color: Stile.testoSecondario
                wrapMode: Text.WordWrap
            }
        }
    }

    FileDialog {
        id: selettoreBackup
        title: qsTr("Salva backup del database")
        fileMode: FileDialog.SaveFile
        nameFilters: [qsTr("Database SQLite (*.db)")]
        onAccepted: {
            pagina.stato.creaBackup(selectedFile)
        }
    }

    FileDialog {
        id: selettoreRipristino
        title: qsTr("Seleziona un backup da ripristinare")
        fileMode: FileDialog.OpenFile
        nameFilters: [qsTr("Database SQLite (*.db)")]
        onAccepted: {
            pagina.backupSelezionato = selectedFile
            confermaRipristino.open()
        }
    }

    FileDialog {
        id: selettoreCsv
        title: qsTr("Salva l'export CSV")
        fileMode: FileDialog.SaveFile
        defaultSuffix: "csv"
        nameFilters: [qsTr("File CSV (*.csv)")]
        onAccepted: pagina.stato.esportaCsv(selectedFile)
    }

    Dialog {
        id: confermaRipristino
        title: qsTr("Conferma ripristino")
        modal: true
        standardButtons: Dialog.Ok | Dialog.Cancel
        Label {
            width: 360
            wrapMode: Text.WordWrap
            text: qsTr("Il database attuale verrà sostituito dal backup selezionato. Dopo la verifica l'app si chiuderà e applicherà il ripristino al successivo avvio.")
        }
        onAccepted: pagina.stato.ripristinaBackup(pagina.backupSelezionato)
    }
}
