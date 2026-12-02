pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Confronto mensile tra entrate e uscite effettive: due barre per mese.
// Ogni voce: { etichetta, anno, entrate, uscite, altezzaEntrate, altezzaUscite, meseIso, selezionato }.
ColumnLayout {
    id: grafico

    property var mesi: []
    property int altezzaBarre: 160
    // Quota dell'altezza delle colonne (0..1), animata dalla pagina.
    property real crescita: 1

    signal sceltoMese(string meseIso)

    spacing: 8

    RowLayout {
        spacing: 16
        Repeater {
            model: [
                { nome: qsTr("Entrate"), colore: Stile.entrata },
                { nome: qsTr("Uscite effettive"), colore: Stile.uscita }
            ]
            delegate: RowLayout {
                required property var modelData
                spacing: 6
                Rectangle { implicitWidth: 12; implicitHeight: 12; radius: 2; color: parent.modelData.colore }
                Label { text: parent.modelData.nome; font.pixelSize: 12; color: Stile.testoSecondario }
            }
        }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 4

        Repeater {
            model: grafico.mesi

            delegate: ColumnLayout {
                id: colonna
                required property var modelData
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                spacing: 4

                // Barre allineate in basso.
                Item {
                    Layout.fillWidth: true
                    Layout.preferredHeight: grafico.altezzaBarre

                    Rectangle {
                        anchors.fill: parent
                        radius: 6
                        color: colonna.modelData.selezionato ? Stile.superficie : "transparent"
                    }

                    Row {
                        id: barre
                        anchors.bottom: parent.bottom
                        anchors.horizontalCenter: parent.horizontalCenter
                        spacing: 3
                        readonly property real larghezzaBarra: Math.max(6, Math.min(22, (colonna.width - 12) / 2))

                        Rectangle {
                            anchors.bottom: parent.bottom
                            width: parent.larghezzaBarra
                            height: Math.max(colonna.modelData.altezzaEntrate > 0 ? 2 : 0,
                                             colonna.modelData.altezzaEntrate * (grafico.altezzaBarre - 8)) * grafico.crescita
                            radius: 2
                            color: Stile.entrata
                        }
                        Rectangle {
                            anchors.bottom: parent.bottom
                            width: parent.larghezzaBarra
                            height: Math.max(colonna.modelData.altezzaUscite > 0 ? 2 : 0,
                                             colonna.modelData.altezzaUscite * (grafico.altezzaBarre - 8)) * grafico.crescita
                            radius: 2
                            color: Stile.uscita
                        }
                    }

                    TapHandler { onTapped: grafico.sceltoMese(colonna.modelData.meseIso) }
                    HoverHandler { id: sopra }
                    ToolTip.visible: sopra.hovered
                    ToolTip.text: qsTr("%1 %2\nEntrate %3\nUscite effettive %4")
                        .arg(colonna.modelData.etichetta).arg(colonna.modelData.anno)
                        .arg(colonna.modelData.entrate).arg(colonna.modelData.uscite)
                }

                Label {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: colonna.modelData.etichetta
                    font.pixelSize: 12
                    font.bold: colonna.modelData.selezionato
                }
            }
        }
    }

    // Valori del mese selezionato, leggibili anche senza passare il mouse.
    Repeater {
        model: grafico.mesi
        delegate: Label {
            required property var modelData
            visible: modelData.selezionato
            Layout.fillWidth: true
            text: qsTr("%1 %2: entrate %3 · uscite effettive %4")
                .arg(modelData.etichetta).arg(modelData.anno).arg(modelData.entrate).arg(modelData.uscite)
            color: Stile.testoSecondario
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
    }
}
