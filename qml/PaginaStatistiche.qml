pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Statistiche del mese: torta e barre delle uscite effettive per gruppo (con
// discesa nelle categorie) e confronto entrate / uscite degli ultimi 6 mesi.
Page {
    id: pagina

    required property StatisticheViewModel statistiche

    signal apriBenzina()

    DialogoMese {
        id: sceltaMese
        meseIso: pagina.statistiche.meseIso
        onScelto: (dataIso) => pagina.statistiche.mostraMese(dataIso)
    }
    property bool largo: false

    // Voce evidenziata nella torta (indice «gruppo» delle voci), -1 nessuna.
    property int evidenziata: -1

    readonly property bool dentroGruppo: statistiche.gruppoAperto.length > 0

    // La pagina prende la misura dal contenitore: una misura implicita fissa evita
    // il ciclo tra la larghezza del contenuto e quella della pagina.
    implicitWidth: 360
    implicitHeight: 640

    onVisibleChanged: if (visible) statistiche.aggiorna()

    // Le barre (per gruppo e degli ultimi 6 mesi) crescono da zero a ogni
    // aggiornamento: la pagina esiste già nascosta, un'animazione alla creazione
    // delle barre finirebbe prima di essere vista.
    property real crescitaBarre: 1
    NumberAnimation {
        id: animazioneBarre
        target: pagina
        property: "crescitaBarre"
        from: 0
        to: 1
        duration: 500
        easing.type: Easing.OutCubic
    }

    Connections {
        target: pagina.statistiche
        function onDatiCambiati() {
            pagina.evidenziata = -1
            animazioneBarre.restart()
        }
    }

    // Tocco su un gruppo: si scende nelle sue categorie; dentro un gruppo si evidenzia.
    function sceltaVoce(gruppo) {
        if (gruppo < 0)
            pagina.evidenziata = -1
        else if (!dentroGruppo)
            statistiche.scendiNelGruppo(gruppo)
        else
            pagina.evidenziata = (pagina.evidenziata === gruppo ? -1 : gruppo)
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
                onClicked: pagina.statistiche.mesePrecedente()
            }
            // Tocco sul mese: scelta rapida di mese e anno.
            ToolButton {
                Layout.fillWidth: true
                // Su telefono solo il mese: con il prefisso verrebbe tagliato.
                text: pagina.largo ? qsTr("Statistiche · %1").arg(pagina.statistiche.titoloMese) : pagina.statistiche.titoloMese
                font.pixelSize: 18
                font.bold: true
                onClicked: sceltaMese.open()
                ToolTip.visible: hovered
                ToolTip.text: qsTr("Scegli il mese")
            }
            ToolButton {
                visible: !pagina.statistiche.meseDiOggi
                text: qsTr("Oggi")
                onClicked: pagina.statistiche.tornaAOggi()
            }
            ToolButton {
                text: "›"
                font.pixelSize: 24
                onClicked: pagina.statistiche.meseSuccessivo()
            }
        }
    }

    ScrollView {
        id: scorrimento
        anchors.fill: parent
        contentWidth: availableWidth

        ColumnLayout {
            x: (scorrimento.availableWidth - width) / 2
            width: Math.min(scorrimento.availableWidth - 32, 1000)
            spacing: 16

            Item { Layout.preferredHeight: 2 }

            // --- Torta e barre (affiancate su desktop) ---------------------------
            GridLayout {
                Layout.fillWidth: true
                columns: pagina.largo ? 2 : 1
                columnSpacing: 32
                rowSpacing: 16

                ColumnLayout {
                    Layout.alignment: Qt.AlignTop | Qt.AlignHCenter
                    spacing: 8

                    RowLayout {
                        Layout.alignment: Qt.AlignHCenter
                        visible: pagina.dentroGruppo
                        Button {
                            flat: true
                            text: qsTr("‹ Tutti i gruppi")
                            font.capitalization: Font.MixedCase
                            onClicked: pagina.statistiche.tornaAiGruppi()
                        }
                    }

                    GraficoTorta {
                        Layout.alignment: Qt.AlignHCenter
                        Layout.preferredWidth: Math.min(scorrimento.availableWidth - 32, 300)
                        Layout.preferredHeight: Math.min(scorrimento.availableWidth - 32, 300)
                        fette: pagina.statistiche.voci
                        selezionato: pagina.evidenziata
                        titoloCentro: pagina.dentroGruppo ? pagina.statistiche.gruppoAperto : qsTr("Uscite effettive")
                        valoreCentro: pagina.statistiche.totaleVista
                        onSceltaFetta: (gruppo) => pagina.sceltaVoce(gruppo)
                    }

                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        Layout.maximumWidth: 300
                        visible: pagina.statistiche.voci.length > 0
                        text: pagina.dentroGruppo
                              ? qsTr("Categorie del gruppo %1.").arg(pagina.statistiche.gruppoAperto)
                              : qsTr("Tocca un gruppo per vedere le sue categorie.")
                        color: Stile.testoSecondario
                        font.pixelSize: 12
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                    }
                }

                // Barre con importo e percentuale: fanno anche da legenda della torta.
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignTop
                    spacing: 10

                    Label {
                        visible: pagina.statistiche.voci.length === 0
                        text: qsTr("Nessuna uscita in questo mese.")
                        color: Stile.testoSecondario
                    }

                    Repeater {
                        model: pagina.statistiche.voci

                        delegate: ColumnLayout {
                            id: barra
                            required property var modelData
                            readonly property bool attenuata: pagina.evidenziata >= 0 && pagina.evidenziata !== modelData.gruppo

                            Layout.fillWidth: true
                            spacing: 3
                            opacity: attenuata ? 0.45 : 1.0

                            TapHandler { onTapped: pagina.sceltaVoce(barra.modelData.gruppo) }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8
                                Rectangle { implicitWidth: 10; implicitHeight: 10; radius: 5; color: barra.modelData.colore }
                                Label {
                                    Layout.fillWidth: true
                                    text: barra.modelData.nome
                                    font.bold: true
                                    elide: Text.ElideRight
                                }
                                Label {
                                    text: barra.modelData.percentuale
                                    color: Stile.testoSecondario
                                    font.pixelSize: 12
                                }
                                Label {
                                    Layout.preferredWidth: 96
                                    horizontalAlignment: Text.AlignRight
                                    text: barra.modelData.importo
                                    font.bold: true
                                }
                                Label {
                                    visible: !pagina.dentroGruppo
                                    text: "›"
                                    color: Stile.testoSecondario
                                }
                            }
                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 8
                                radius: 4
                                color: Stile.separatore
                                Rectangle {
                                    width: parent.width * barra.modelData.lunghezza * pagina.crescitaBarre
                                    height: parent.height
                                    radius: 4
                                    color: barra.modelData.colore
                                }
                            }
                        }
                    }

                    Label {
                        Layout.fillWidth: true
                        text: pagina.statistiche.controllo
                        color: pagina.statistiche.controlloOk ? Stile.testoSecondario : Stile.pericolo
                        font.pixelSize: 12
                        wrapMode: Text.WordWrap
                    }
                }
            }

            // --- Ultimi 6 mesi ------------------------------------------------------
            Label {
                Layout.topMargin: 8
                text: qsTr("Entrate e uscite effettive degli ultimi 6 mesi")
                font.bold: true
                font.pixelSize: 16
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }

            GraficoAndamento {
                Layout.fillWidth: true
                mesi: pagina.statistiche.andamento
                crescita: pagina.crescitaBarre
                onSceltoMese: (meseIso) => pagina.statistiche.mostraMese(meseIso)
            }

            // Registro benzina: un collegamento discreto in fondo.
            ItemDelegate {
                id: collegamentoBenzina
                Layout.fillWidth: true
                Layout.topMargin: 8
                leftPadding: 16
                rightPadding: 16
                onClicked: pagina.apriBenzina()
                background: Rectangle {
                    radius: Stile.raggioCampo
                    color: collegamentoBenzina.pressed ? Stile.tenue : "transparent"
                    border.color: Stile.separatore
                }
                contentItem: RowLayout {
                    spacing: 12
                    Icona {
                        nome: "carburante"
                        implicitWidth: 20
                        implicitHeight: 20
                    }
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Registro benzina")
                        color: Stile.testoSecondario
                    }
                    Label {
                        text: "›"
                        color: Stile.testoSecondario
                    }
                }
            }

            Item { Layout.preferredHeight: 24 }
        }
    }
}
