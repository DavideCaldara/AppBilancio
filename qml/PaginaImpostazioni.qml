pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Dialogs
import QtQuick.Layouts

// Impostazioni: aspetto, riconciliazione, database, backup, strumenti di sviluppo e azzeramento.
Page {
    id: pagina

    required property StatoViewModel stato
    required property BackupAutomaticoViewModel backupAutomatico
    required property PreferenzeViewModel preferenze
    property url backupSelezionato: ""

    signal apriRiconciliazione()
    signal apriCategorie()
    signal apriNovita()
    required property NovitaViewModel novita

    onVisibleChanged: if (visible) stato.aggiorna()

    // Porta in vista la sezione del backup (dal promemoria in home).
    function mostraBackup() {
        Qt.callLater(() => {
            const flick = scorrimento.contentItem
            const y = gruppoBackup.mapToItem(flick.contentItem, 0, 0).y - 16
            flick.contentY = Math.max(0, Math.min(y, flick.contentHeight - flick.height))
        })
    }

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

            Gruppo {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                title: qsTr("Aspetto")

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 0
                    Repeater {
                        model: [qsTr("Come il dispositivo"), qsTr("Chiaro"), qsTr("Scuro")]
                        delegate: RadioButton {
                            required property int index
                            required property string modelData
                            text: modelData
                            checked: pagina.preferenze.tema === index
                            onClicked: pagina.preferenze.tema = index
                        }
                    }
                }
            }

            Gruppo {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                title: qsTr("Categorie")

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Aggiungi, rinomina, riordina, archivia o elimina gruppi e categorie.")
                        wrapMode: Text.WordWrap
                        color: Stile.testoSecondario
                    }
                    Button {
                        text: qsTr("Gestisci le categorie")
                        onClicked: pagina.apriCategorie()
                    }
                }
            }

            Gruppo {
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

            Gruppo {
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

            Gruppo {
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

            Gruppo {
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
                    Button {
                        visible: Qt.platform.os === "android"
                        text: qsTr("Condividi CSV")
                        highlighted: true
                        onClicked: pagina.stato.condividiCsv()
                    }
                    Label {
                        Layout.fillWidth: true
                        visible: text.length > 0
                        text: pagina.stato.esitoEsportazioneCsv
                        wrapMode: Text.WordWrap
                    }
                }
            }

            Gruppo {
                id: gruppoBackup
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                title: qsTr("Backup database")

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Crea una copia coerente del database. Su Android puoi condividerla con le app disponibili.")
                        wrapMode: Text.WordWrap
                        color: Stile.testoSecondario
                    }
                    Label {
                        Layout.fillWidth: true
                        text: pagina.stato.ultimoBackup
                        wrapMode: Text.WordWrap
                        font.bold: pagina.stato.promemoriaBackup
                        color: pagina.stato.promemoriaBackup ? Stile.avviso : Stile.testoSecondario
                    }
                    Button {
                        visible: Qt.platform.os !== "android"
                        text: qsTr("Crea backup")
                        highlighted: true
                        onClicked: selettoreBackup.open()
                    }
                    Button {
                        visible: Qt.platform.os === "android"
                        text: qsTr("Crea e condividi backup")
                        highlighted: true
                        onClicked: pagina.stato.condividiBackup()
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
                    Button {
                        visible: Qt.platform.os === "android"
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

                    // Backup automatico: solo sul telefono.
                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.topMargin: 12
                        visible: pagina.backupAutomatico.disponibile
                        spacing: 8

                        Label {
                            text: qsTr("Backup automatico")
                            font.bold: true
                        }
                        Label {
                            Layout.fillWidth: true
                            text: qsTr("Ogni 7 giorni, quando apri l'app, salva una copia nella cartella che scegli e tiene le ultime 5. Le copie non sono cifrate e restano sul telefono: ogni tanto crea e condividi anche un backup da tenere altrove.")
                            wrapMode: Text.WordWrap
                            color: Stile.testoSecondario
                        }
                        Label {
                            Layout.fillWidth: true
                            visible: pagina.backupAutomatico.attivo
                            text: pagina.backupAutomatico.nomeCartella.length > 0
                                ? qsTr("Cartella: %1").arg(pagina.backupAutomatico.nomeCartella)
                                : qsTr("Cartella scelta")
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            Layout.fillWidth: true
                            visible: pagina.backupAutomatico.attivo
                            text: pagina.backupAutomatico.ultimaCopia
                            wrapMode: Text.WordWrap
                            color: Stile.testoSecondario
                        }
                        Label {
                            Layout.fillWidth: true
                            visible: text.length > 0
                            text: pagina.backupAutomatico.errore
                            wrapMode: Text.WordWrap
                            color: Stile.pericolo
                        }
                        Button {
                            visible: pagina.backupAutomatico.attivo
                            text: qsTr("Fai una copia adesso")
                            onClicked: pagina.backupAutomatico.copiaOra()
                        }
                        Button {
                            text: pagina.backupAutomatico.attivo ? qsTr("Cambia cartella") : qsTr("Scegli la cartella")
                            onClicked: selettoreCartella.open()
                        }
                        Button {
                            visible: pagina.backupAutomatico.attivo
                            flat: true
                            text: qsTr("Disattiva")
                            font.capitalization: Font.MixedCase
                            onClicked: pagina.backupAutomatico.disattiva()
                        }
                    }
                }
            }

            Gruppo {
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

            Gruppo {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                title: qsTr("Novità e versioni")

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Versione installata: %1").arg(pagina.novita.versione)
                        color: Stile.testoSecondario
                    }
                    Button {
                        text: qsTr("Vedi le novità")
                        onClicked: pagina.apriNovita()
                    }
                }
            }

            Gruppo {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                title: qsTr("Azzera tutto")

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Cancella tutti i dati e le preferenze: l'app riparte come appena installata. Prima conviene creare un backup.")
                        wrapMode: Text.WordWrap
                        color: Stile.testoSecondario
                    }
                    Button {
                        text: qsTr("Cancella tutti i dati")
                        highlighted: true
                        Material.accent: Stile.pericolo
                        onClicked: primaConfermaAzzeramento.open()
                    }
                    Label {
                        Layout.fillWidth: true
                        visible: text.length > 0
                        text: pagina.stato.esitoAzzeramento
                        color: Stile.pericolo
                        wrapMode: Text.WordWrap
                    }
                }
            }

            Item { Layout.preferredHeight: 16 }
        }
    }

    FileDialog {
        id: selettoreBackup
        title: qsTr("Salva backup del database")
        fileMode: FileDialog.SaveFile
        nameFilters: Qt.platform.os === "android" ? [] : [qsTr("Database SQLite (*.db)")]
        onAccepted: {
            pagina.stato.creaBackup(selectedFile)
        }
    }

    FolderDialog {
        id: selettoreCartella
        title: qsTr("Cartella del backup automatico")
        onAccepted: pagina.backupAutomatico.scegliCartella(selectedFolder)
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

    DialogoBase {
        id: confermaRipristino
        title: qsTr("Conferma ripristino")
        standardButtons: Dialog.Ok | Dialog.Cancel
        Label {
            width: confermaRipristino.larghezzaContenuto
            wrapMode: Text.WordWrap
            text: qsTr("Il database attuale verrà sostituito dal backup selezionato. Dopo la verifica l'app si chiuderà e applicherà il ripristino al successivo avvio.")
        }
        onAccepted: pagina.stato.ripristinaBackup(pagina.backupSelezionato)
    }

    // Azzeramento: due conferme, la seconda con il pulsante rosso.
    DialogoBase {
        id: primaConfermaAzzeramento
        title: qsTr("Cancellare tutti i dati?")
        Label {
            width: primaConfermaAzzeramento.larghezzaContenuto
            wrapMode: Text.WordWrap
            text: qsTr("Verranno cancellati movimenti, categorie, regole ricorrenti, strumenti e valutazioni, riconciliazioni, rifornimenti e preferenze. Se vuoi poter tornare indietro, annulla e crea prima un backup.")
        }
        standardButtons: Dialog.Cancel | Dialog.Ok
        Component.onCompleted: {
            standardButton(Dialog.Ok).text = qsTr("Continua")
        }
        onAccepted: secondaConfermaAzzeramento.open()
    }

    DialogoBase {
        id: secondaConfermaAzzeramento
        title: qsTr("Ultima conferma")
        Label {
            width: secondaConfermaAzzeramento.larghezzaContenuto
            wrapMode: Text.WordWrap
            text: qsTr("I dati cancellati non si possono recuperare, salvo da un backup. L'app si chiuderà e alla prossima apertura partirà vuota.")
        }
        // Solo «Cancella tutto» è rosso e pieno; «Annulla» resta neutro.
        footer: DialogButtonBox {
            Button {
                text: qsTr("Annulla")
                flat: true
                DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
            }
            Button {
                id: pulsanteCancella
                text: qsTr("Cancella tutto")
                DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
                // Disegnato a mano: la pulsantiera Material imporrebbe lo stile piatto.
                background: Rectangle {
                    implicitHeight: 40
                    radius: height / 2
                    color: pulsanteCancella.pressed ? Qt.darker(Stile.pericolo, 1.15) : Stile.pericolo
                }
                contentItem: Label {
                    text: pulsanteCancella.text
                    font.bold: true
                    color: Stile.scuro ? "#1b0b0b" : "#ffffff"
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                leftPadding: 20
                rightPadding: 20
            }
        }
        onAccepted: if (pagina.stato.azzeraTutto()) Qt.quit()
    }
}
