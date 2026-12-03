pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Tastierino numerico: compone l'importo un carattere alla volta.
GridLayout {
    id: tastierino

    signal carattere(string valore)
    signal cancella()

    columns: 3
    rowSpacing: 4
    columnSpacing: 4

    Repeater {
        // Il tasto vuoto in fondo è la cancellazione, con l'icona disegnata
        // (il simbolo ⌫ manca nel font di Android).
        model: ["1", "2", "3", "4", "5", "6", "7", "8", "9", ",", "0", ""]

        delegate: Button {
            id: tasto
            required property string modelData
            readonly property bool cancellazione: modelData.length === 0
            Layout.fillWidth: true
            Layout.preferredHeight: 52
            text: modelData
            font.pixelSize: 22
            flat: true
            focusPolicy: Qt.NoFocus
            onClicked: cancellazione ? tastierino.cancella() : tastierino.carattere(modelData)
            Accessible.name: cancellazione ? qsTr("Cancella") : modelData

            Icona {
                anchors.centerIn: parent
                visible: tasto.cancellazione
                width: 24
                height: 24
                nome: "cancella"
                colore: Material.foreground
            }
        }
    }
}
