pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Ricerca testuale e filtro per categoria della lista dei movimenti.
ColumnLayout {
    id: barra

    required property HomeViewModel home
    property bool largo: false
    // Voce del filtro scelta (null finché l'elenco non è arrivato).
    readonly property var voceFiltro: categoria.voceScelta
    readonly property real altezzaFinestra: Window.height

    spacing: 4

    // Cerchio di una voce del filtro: «tutte» con la griglia nell'accento,
    // i trasferimenti con le frecce, gruppi e categorie nel loro colore.
    component CerchioFiltro: IconaCategoria {
        property var voce: null
        readonly property string tipoVoce: voce ? voce.tipo : "tutte"
        tipo: tipoVoce === "trasferimenti" ? "trasferimento" : ""
        categoria: voce ? voce.nome : ""
        colore: tipoVoce === "tutte" ? Stile.accento.toString() : (voce ? voce.colore : "")
        icona: tipoVoce === "tutte" ? "griglia" : (voce ? voce.icona : "")
    }

    function attivaRicerca() {
        ricerca.forceActiveFocus()
    }

    // Applica subito il testo scritto, senza aspettare la pausa. Va chiamata prima
    // di cambiare un altro filtro: il cambio riporta nel campo il testo applicato.
    function applicaRicerca() {
        attesaRicerca.stop()
        barra.home.testoRicerca = ricerca.text
    }

    // La ricerca parte quando si smette di scrivere, non a ogni lettera.
    Timer {
        id: attesaRicerca
        interval: 250
        onTriggered: barra.applicaRicerca()
    }

    GridLayout {
        Layout.fillWidth: true
        columns: barra.largo ? 2 : 1
        columnSpacing: 12
        rowSpacing: 0

        CampoTesto {
            id: ricerca
            Layout.fillWidth: true
            text: barra.home.testoRicerca
            onTextEdited: attesaRicerca.restart()
            inputMethodHints: Qt.ImhNoPredictiveText
            leftPadding: 46
            rightPadding: azzeraRicerca.visible ? azzeraRicerca.width + 8 : 20
            Material.containerStyle: Material.Outlined

            // Ricerca a capsula con la lente.
            background: Rectangle {
                implicitHeight: 48
                radius: height / 2
                color: Stile.tenue
                border.width: ricerca.activeFocus ? 2 : 0
                border.color: Stile.accento
            }
            Icona {
                anchors.left: parent.left
                anchors.leftMargin: 16
                anchors.verticalCenter: parent.verticalCenter
                width: 20
                height: 20
                nome: "cerca"
            }
            // Segnaposto fisso dentro la capsula (quello del Material salirebbe sul bordo).
            Label {
                anchors.left: parent.left
                anchors.leftMargin: ricerca.leftPadding
                anchors.verticalCenter: parent.verticalCenter
                visible: ricerca.text.length === 0
                text: qsTr("Cerca nei movimenti")
                color: Stile.testoSecondario
            }

            PulsanteIcona {
                id: azzeraRicerca
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                visible: ricerca.text.length > 0
                nomeIcona: "chiudi"
                aiuto: qsTr("Cancella la ricerca")
                onClicked: {
                    ricerca.clear()
                    barra.applicaRicerca()
                }
            }
        }

        Tendina {
            id: categoria

            // Voce scelta (null finché l'elenco non è arrivato).
            readonly property var voceScelta: currentIndex >= 0 ? barra.home.opzioniFiltro[currentIndex] : null
            readonly property bool filtrata: barra.home.filtroCategoria !== 0

            // Su desktop larghezza fissa accanto alla ricerca; capsula come la ricerca.
            Layout.fillWidth: !barra.largo
            Layout.preferredWidth: barra.largo ? 280 : -1
            Layout.topMargin: barra.largo ? 0 : 8
            Material.containerStyle: Material.Outlined
            leftPadding: 10
            rightPadding: 44
            background: Rectangle {
                implicitHeight: 48
                radius: height / 2
                // Con un filtro attivo la capsula prende l'accento tenue.
                color: categoria.filtrata ? Stile.accentoTenue : Stile.tenue
                border.width: categoria.activeFocus ? 2 : 0
                border.color: Stile.accento
                Behavior on color { ColorAnimation { duration: 150 } }
            }
            contentItem: RowLayout {
                spacing: 10
                CerchioFiltro {
                    voce: barra.voceFiltro
                    implicitWidth: 30
                    implicitHeight: 30
                }
                Label {
                    Layout.fillWidth: true
                    text: categoria.displayText
                    elide: Text.ElideRight
                    verticalAlignment: Text.AlignVCenter
                    font.bold: categoria.filtrata
                }
            }
            indicator: Icona {
                x: categoria.width - width - 16
                y: (categoria.height - height) / 2
                width: 18
                height: 18
                nome: "giu"
                rotation: categoria.popup.visible ? 180 : 0
                Behavior on rotation { NumberAnimation { duration: 150; easing.type: Easing.OutCubic } }
            }

            model: barra.home.opzioniFiltro
            textRole: "nome"
            valueRole: "id"
            // Ricalcolato anche quando arriva l'elenco, altrimenti resta vuota.
            currentIndex: count > 0 ? indexOfValue(barra.home.filtroCategoria) : -1
            displayText: currentIndex >= 0 ? currentText : qsTr("Tutte le categorie")
            onActivated: {
                const scelta = currentValue // applicaRicerca() può ricalcolare currentIndex
                barra.applicaRicerca()
                barra.home.filtroCategoria = scelta
            }
            onPressedChanged: if (pressed) barra.home.aggiornaOpzioniFiltro()

            // Scheda arrotondata sotto la capsula, allineata a destra se più larga.
            popup: Popup {
                y: categoria.height + 6
                width: Math.max(categoria.width, 320)
                x: categoria.width - width
                height: Math.min(contentItem.implicitHeight + topPadding + bottomPadding,
                                 barra.altezzaFinestra * 0.6)
                padding: 6
                transformOrigin: Item.Top

                enter: Transition {
                    NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 140 }
                    NumberAnimation { property: "scale"; from: 0.96; to: 1; duration: 140; easing.type: Easing.OutCubic }
                }
                exit: Transition {
                    NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 100 }
                }

                background: Rectangle {
                    radius: Stile.raggioCampo + 4
                    color: Stile.superficie
                    border.color: Stile.separatore
                }
                contentItem: ListView {
                    clip: true
                    implicitHeight: contentHeight
                    model: categoria.delegateModel
                    currentIndex: categoria.highlightedIndex
                    highlightMoveDuration: 0
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollIndicator.vertical: ScrollIndicator {}
                }
            }

            delegate: ItemDelegate {
                id: riga
                required property var modelData
                required property int index
                readonly property bool scelta: categoria.currentIndex === index
                readonly property bool gruppo: modelData.tipo === "gruppo"
                readonly property bool interna: modelData.tipo === "categoria"
                // Spazio sopra ogni gruppo (e prima del primo) per separare i blocchi.
                readonly property int stacco: gruppo ? 8 : 0

                width: ListView.view.width
                implicitHeight: (interna ? 44 : 52) + stacco
                topInset: stacco
                topPadding: stacco
                bottomPadding: 0
                leftPadding: interna ? 34 : 8
                rightPadding: 12
                highlighted: categoria.highlightedIndex === index
                opacity: modelData.archiviata ? 0.55 : 1

                background: Rectangle {
                    radius: Stile.raggioPiccolo
                    color: riga.scelta ? Stile.accentoTenue
                         : (riga.highlighted || riga.hovered || riga.down) ? Stile.tenue : "transparent"
                }
                // Filo del colore del gruppo che lega le categorie al loro gruppo.
                Rectangle {
                    visible: riga.interna
                    x: 23
                    width: 2
                    height: riga.height
                    radius: 1
                    color: riga.modelData.colore.length > 0 ? Stile.velato(riga.modelData.colore) : Stile.separatore
                }

                contentItem: RowLayout {
                    spacing: 12
                    CerchioFiltro {
                        voce: riga.modelData
                        implicitWidth: riga.interna ? 30 : 34
                        implicitHeight: implicitWidth
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 0
                        Label {
                            Layout.fillWidth: true
                            text: riga.modelData.nome
                            elide: Text.ElideRight
                            font.bold: !riga.interna || riga.scelta
                        }
                        Label {
                            Layout.fillWidth: true
                            visible: text.length > 0
                            text: riga.modelData.archiviata ? qsTr("Archiviata")
                                : riga.gruppo ? qsTr("Tutto il gruppo") : ""
                            color: Stile.testoSecondario
                            font.pixelSize: 12
                            elide: Text.ElideRight
                        }
                    }
                    Icona {
                        visible: riga.scelta
                        Layout.preferredWidth: 18
                        Layout.preferredHeight: 18
                        nome: "spunta"
                        colore: Stile.accento
                        spessore: 2.5
                    }
                }
            }
        }
    }

    RowLayout {
        Layout.fillWidth: true
        visible: barra.home.filtroAttivo

        Label {
            Layout.fillWidth: true
            text: barra.home.riepilogoFiltro
            color: Stile.testoSecondario
            font.pixelSize: 13
            wrapMode: Text.WordWrap
        }
        CheckBox {
            visible: barra.home.testoRicerca.trim().length > 0
            text: qsTr("In tutti i mesi")
            checked: barra.home.cercaInTuttiIMesi
            onToggled: {
                const ovunque = checked // applicaRicerca() può ricalcolare checked
                barra.applicaRicerca()
                barra.home.cercaInTuttiIMesi = ovunque
            }
        }
        Button {
            flat: true
            text: qsTr("Azzera filtri")
            font.capitalization: Font.MixedCase
            onClicked: barra.home.azzeraFiltri()
        }
    }
}
