pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Riquadro della home: liquidità in evidenza e totali del mese.
Pane {
    id: riepilogo

    required property HomeViewModel home
    property bool largo: false

    signal apriRiepilogo()

    padding: 18
    Material.elevation: 0
    Material.roundedScale: Material.ExtraLargeScale
    Material.background: Stile.superficie

    ColumnLayout {
        anchors.fill: parent
        spacing: 14

        ColumnLayout {
            spacing: 2
            Label {
                text: qsTr("Liquidità disponibile a fine mese")
                color: Stile.testoSecondario
                font.pixelSize: 13
            }
            Label {
                text: riepilogo.home.liquidita
                font.pixelSize: 34
                font.bold: true
                color: riepilogo.home.liquiditaNegativa ? Stile.uscita : Material.foreground
            }
        }

        GridLayout {
            Layout.fillWidth: true
            columns: riepilogo.largo ? 4 : 2
            columnSpacing: 16
            rowSpacing: 10

            VoceRiepilogo {
                etichetta: qsTr("Variazione del mese")
                valore: riepilogo.home.variazione
                colore: riepilogo.home.segnoVariazione < 0 ? Stile.uscita
                       : (riepilogo.home.segnoVariazione > 0 ? Stile.entrata : Material.foreground)
            }
            VoceRiepilogo {
                etichetta: qsTr("Entrate")
                valore: riepilogo.home.entrate
                colore: Stile.entrata
            }
            VoceRiepilogo {
                etichetta: qsTr("Uscite effettive")
                valore: riepilogo.home.usciteEffettive
                colore: Stile.uscita
            }
            VoceRiepilogo {
                etichetta: qsTr("Versato in investimenti")
                valore: riepilogo.home.versato
                colore: Stile.trasferimento
            }
        }

        Button {
            Layout.alignment: Qt.AlignRight
            flat: true
            text: qsTr("Riepilogo per categoria ›")
            font.capitalization: Font.MixedCase
            onClicked: riepilogo.apriRiepilogo()
        }
    }

    component VoceRiepilogo: ColumnLayout {
        property string etichetta
        property string valore
        property color colore
        Layout.fillWidth: true
        Layout.preferredWidth: 1
        spacing: 0
        Label {
            Layout.fillWidth: true
            text: parent.etichetta
            color: Stile.testoSecondario
            font.pixelSize: 12
            elide: Text.ElideRight
        }
        Label {
            Layout.fillWidth: true
            text: parent.valore
            color: parent.colore
            font.pixelSize: 17
            font.bold: true
            elide: Text.ElideRight
        }
    }
}
