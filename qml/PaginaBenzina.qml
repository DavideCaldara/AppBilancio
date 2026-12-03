pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Registro benzina: riepilogo «da pieno a pieno», spesa per mese e rifornimenti.
Page {
    id: pagina

    required property BenzinaViewModel benzina
    property bool largo: false

    signal chiudi()

    // Mese del grafico di cui si legge l'importo (all'inizio il più recente).
    property int meseScelto: 11

    Component.onCompleted: benzina.aggiorna()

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
                text: qsTr("Registro benzina")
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
            spacing: 16

            Item { Layout.preferredHeight: 4 }

            // --- Riepilogo ------------------------------------------------------------
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: riepilogo.implicitHeight + 36
                radius: Stile.raggioRiquadro
                color: Stile.superficie

                ColumnLayout {
                    id: riepilogo
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 18
                    spacing: 14

                    // Contachilometri dell'auto, aggiornabile anche senza rifornimento.
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 12

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Label {
                                text: qsTr("Contachilometri")
                                color: Stile.testoSecondario
                                font.pixelSize: 12
                            }
                            Label {
                                Layout.fillWidth: true
                                text: pagina.benzina.contachilometri.length > 0 ? pagina.benzina.contachilometri : "—"
                                font.pixelSize: 28
                                font.bold: true
                                elide: Text.ElideRight
                            }
                            Label {
                                Layout.fillWidth: true
                                visible: text.length > 0
                                text: pagina.benzina.contachilometriNota
                                color: Stile.testoSecondario
                                font.pixelSize: 12
                                wrapMode: Text.WordWrap
                            }
                        }
                        Button {
                            text: qsTr("Aggiorna")
                            font.capitalization: Font.MixedCase
                            Material.roundedScale: Material.FullScale
                            Material.elevation: 0
                            Material.background: Stile.accentoTenue
                            Material.foreground: Stile.accento
                            onClicked: dialogoKm.apri()
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 1
                        color: Stile.separatore
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        rowSpacing: 14
                        columnSpacing: 12

                        Voce { etichetta: qsTr("Costo ogni 100 km"); valore: pagina.benzina.costoMedio; evidenza: true }
                        Voce { etichetta: qsTr("Km medi tra un pieno e l'altro"); valore: pagina.benzina.kmMedi }
                    }
                    Label {
                        Layout.fillWidth: true
                        visible: pagina.benzina.ultimo.length > 0
                        text: qsTr("Ultimo rifornimento: %1").arg(pagina.benzina.ultimo)
                        color: Stile.testoSecondario
                        font.pixelSize: 13
                        wrapMode: Text.WordWrap
                    }
                }
            }

            // --- Spesa per mese ---------------------------------------------------------
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: grafico.implicitHeight + 36
                radius: Stile.raggioRiquadro
                color: Stile.superficie

                ColumnLayout {
                    id: grafico
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 18
                    spacing: 10

                    Label {
                        text: qsTr("Spesa in carburante per mese")
                        font.pixelSize: 15
                        font.bold: true
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 120
                        spacing: 4

                        Repeater {
                            model: pagina.benzina.mesi
                            delegate: Item {
                                id: colonna
                                required property var modelData
                                required property int index
                                Layout.fillWidth: true
                                Layout.fillHeight: true

                                Rectangle {
                                    anchors.bottom: etichettaMese.top
                                    anchors.bottomMargin: 4
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    width: Math.min(18, parent.width - 4)
                                    height: Math.max(colonna.modelData.altezza > 0 ? 3 : 0,
                                                     colonna.modelData.altezza * (colonna.height - etichettaMese.height - 8))
                                    radius: 4
                                    color: colonna.index === pagina.meseScelto ? Stile.accento : Qt.alpha(Stile.accento, 0.45)
                                    Behavior on height { NumberAnimation { duration: 400; easing.type: Easing.OutCubic } }
                                }
                                Label {
                                    id: etichettaMese
                                    anchors.bottom: parent.bottom
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: colonna.modelData.etichetta
                                    font.pixelSize: 10
                                    font.bold: colonna.index === pagina.meseScelto
                                    color: Stile.testoSecondario
                                }
                                TapHandler { onTapped: pagina.meseScelto = colonna.index }
                            }
                        }
                    }

                    Label {
                        readonly property var mese: pagina.benzina.mesi.length > pagina.meseScelto
                                                    ? pagina.benzina.mesi[pagina.meseScelto] : null
                        visible: mese !== null
                        text: mese ? qsTr("%1: %2").arg(mese.titolo, mese.importo) : ""
                        color: Stile.testoSecondario
                        font.pixelSize: 13
                    }
                }
            }

            // --- Rifornimenti ----------------------------------------------------------
            RowLayout {
                Layout.fillWidth: true
                Label {
                    Layout.fillWidth: true
                    text: qsTr("Rifornimenti")
                    font.pixelSize: 18
                    font.bold: true
                }
                Button {
                    flat: true
                    text: qsTr("+ Aggiungi")
                    font.capitalization: Font.MixedCase
                    onClicked: dialogoRifornimento.nuovo()
                }
            }

            Label {
                Layout.fillWidth: true
                visible: pagina.benzina.rifornimenti === 0
                text: qsTr("Nessun rifornimento. Quando registri un'uscita di carburante scrivi i km del contachilometri: il rifornimento compare qui.")
                color: Stile.testoSecondario
                wrapMode: Text.WordWrap
            }

            Rectangle {
                Layout.fillWidth: true
                visible: pagina.benzina.rifornimenti > 0
                implicitHeight: elenco.implicitHeight + 12
                radius: Stile.raggioRiquadro
                color: Stile.superficie

                ColumnLayout {
                    id: elenco
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.topMargin: 6
                    spacing: 0

                    Repeater {
                        model: pagina.benzina.righe
                        delegate: ItemDelegate {
                            id: riga
                            required property var modelData
                            required property int index
                            Layout.fillWidth: true
                            leftPadding: 16
                            rightPadding: 16
                            onClicked: dialogoRifornimento.modifica(modelData)
                            background: Rectangle {
                                color: riga.pressed ? Stile.tenue : "transparent"
                                radius: Stile.raggioCampo
                            }

                            contentItem: RowLayout {
                                spacing: 12
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 1
                                    Label {
                                        Layout.fillWidth: true
                                        text: riga.modelData.data + "  ·  " + riga.modelData.km
                                        font.pixelSize: 15
                                        elide: Text.ElideRight
                                    }
                                    Label {
                                        Layout.fillWidth: true
                                        visible: text.length > 0
                                        text: [riga.modelData.kmParziali, riga.modelData.costo100]
                                              .filter(t => t.length > 0).join("  ·  ")
                                        font.pixelSize: 12
                                        color: Stile.testoSecondario
                                        elide: Text.ElideRight
                                    }
                                    Label {
                                        Layout.fillWidth: true
                                        visible: text.length > 0
                                        text: [riga.modelData.nota,
                                               riga.modelData.collegato ? "" : qsTr("senza movimento")]
                                              .filter(t => t.length > 0).join("  ·  ")
                                        font.pixelSize: 12
                                        font.italic: true
                                        color: Stile.testoSecondario
                                        elide: Text.ElideRight
                                    }
                                }
                                Label {
                                    text: riga.modelData.importo
                                    font.pixelSize: 15
                                    font.bold: true
                                }
                            }
                        }
                    }
                }
            }

            Item { Layout.preferredHeight: 24 }
        }
    }

    // Voce del riepilogo: etichetta e valore.
    component Voce: ColumnLayout {
        property string etichetta
        property string valore
        property bool evidenza: false
        Layout.fillWidth: true
        Layout.preferredWidth: 1
        spacing: 2
        Label {
            Layout.fillWidth: true
            text: parent.etichetta
            color: Stile.testoSecondario
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
        Label {
            Layout.fillWidth: true
            text: parent.valore
            font.pixelSize: 20
            font.bold: true
            color: parent.evidenza ? Stile.accento : Material.foreground
            elide: Text.ElideRight
        }
    }

    // --- Nuovo rifornimento o correzione ------------------------------------------

    Dialog {
        id: dialogoRifornimento
        property var idRifornimento: 0
        property string dataIso: ""

        function nuovo() {
            pagina.benzina.azzeraEsito()
            idRifornimento = 0
            dataIso = pagina.benzina.oggiIso
            campoKm.text = ""; campoImporto.text = ""; campoLitri.text = ""; campoNota.text = ""
            title = qsTr("Nuovo rifornimento")
            open()
        }
        function modifica(riga) {
            pagina.benzina.azzeraEsito()
            idRifornimento = riga.id
            dataIso = riga.dataIso
            campoKm.text = riga.kmTesto; campoImporto.text = riga.importoTesto
            campoLitri.text = riga.litriTesto; campoNota.text = riga.nota
            title = qsTr("Rifornimento del %1").arg(riga.data)
            open()
        }

        modal: true
        anchors.centerIn: Overlay.overlay
        width: Math.min(420, (Overlay.overlay ? Overlay.overlay.width : 420) - 32)
        standardButtons: Dialog.Cancel | Dialog.Save

        ColumnLayout {
            width: Math.min(420, (Overlay.overlay ? Overlay.overlay.width : 420) - 32) - 48
            spacing: 10

            RowLayout {
                Layout.fillWidth: true
                Label { text: qsTr("Data"); color: Stile.testoSecondario }
                Button {
                    Layout.fillWidth: true
                    flat: true
                    font.capitalization: Font.MixedCase
                    text: dialogoRifornimento.dataIso.length > 0
                          ? new Date(dialogoRifornimento.dataIso + "T12:00:00").toLocaleDateString(Qt.locale(), "d MMMM yyyy")
                          : ""
                    onClicked: sceltaData.open()
                }
            }
            CampoTesto {
                id: campoKm
                Layout.fillWidth: true
                placeholderText: qsTr("Km sul contachilometri")
                inputMethodHints: Qt.ImhDigitsOnly
            }
            CampoTesto {
                id: campoImporto
                Layout.fillWidth: true
                placeholderText: qsTr("Importo (€)")
                inputMethodHints: Qt.ImhFormattedNumbersOnly
            }
            CampoTesto {
                id: campoLitri
                Layout.fillWidth: true
                placeholderText: qsTr("Litri (facoltativo)")
                inputMethodHints: Qt.ImhFormattedNumbersOnly
            }
            CampoTesto {
                id: campoNota
                Layout.fillWidth: true
                placeholderText: qsTr("Nota (facoltativa)")
            }
            Label {
                Layout.fillWidth: true
                visible: text.length > 0
                text: pagina.benzina.esito
                color: Stile.pericolo
                wrapMode: Text.WordWrap
            }
            Button {
                visible: dialogoRifornimento.idRifornimento !== 0
                flat: true
                text: qsTr("Elimina questo rifornimento")
                font.capitalization: Font.MixedCase
                Material.foreground: Stile.pericolo
                onClicked: {
                    if (pagina.benzina.elimina(dialogoRifornimento.idRifornimento))
                        dialogoRifornimento.close()
                }
            }
        }

        // Il dialogo resta aperto se qualcosa non va (l'errore compare sopra).
        onAccepted: {
            if (!pagina.benzina.salva(idRifornimento, dataIso, campoKm.text, campoImporto.text, campoLitri.text, campoNota.text))
                Qt.callLater(dialogoRifornimento.open)
        }
    }

    // --- Aggiornamento del contachilometri ----------------------------------------

    Dialog {
        id: dialogoKm

        function apri() {
            pagina.benzina.azzeraEsito()
            campoContachilometri.text = pagina.benzina.contachilometriTesto
            open()
            campoContachilometri.forceActiveFocus()
            campoContachilometri.selectAll()
        }

        title: qsTr("Aggiorna i km")
        modal: true
        anchors.centerIn: Overlay.overlay
        width: Math.min(420, (Overlay.overlay ? Overlay.overlay.width : 420) - 32)
        standardButtons: Dialog.Cancel | Dialog.Save

        ColumnLayout {
            width: Math.min(420, (Overlay.overlay ? Overlay.overlay.width : 420) - 32) - 48
            spacing: 10

            Label {
                Layout.fillWidth: true
                text: qsTr("I km che leggi oggi sul contachilometri. Non cambiano i calcoli dei rifornimenti.")
                color: Stile.testoSecondario
                font.pixelSize: 13
                wrapMode: Text.WordWrap
            }
            CampoTesto {
                id: campoContachilometri
                Layout.fillWidth: true
                placeholderText: qsTr("Km sul contachilometri")
                inputMethodHints: Qt.ImhDigitsOnly
                onAccepted: dialogoKm.accept()
            }
            Label {
                Layout.fillWidth: true
                visible: text.length > 0
                text: pagina.benzina.esito
                color: Stile.pericolo
                wrapMode: Text.WordWrap
            }
        }

        // Il dialogo resta aperto se qualcosa non va (l'errore compare sopra).
        onAccepted: {
            if (!pagina.benzina.aggiornaKm(campoContachilometri.text))
                Qt.callLater(dialogoKm.open)
        }
    }

    DialogoData {
        id: sceltaData
        dataIso: dialogoRifornimento.dataIso
        onScelta: (iso) => dialogoRifornimento.dataIso = iso
    }
}
