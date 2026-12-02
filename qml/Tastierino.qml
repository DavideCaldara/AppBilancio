pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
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
        model: ["1", "2", "3", "4", "5", "6", "7", "8", "9", ",", "0", "⌫"]

        delegate: Button {
            required property string modelData
            Layout.fillWidth: true
            Layout.preferredHeight: 52
            text: modelData
            font.pixelSize: 22
            flat: true
            focusPolicy: Qt.NoFocus
            onClicked: modelData === "⌫" ? tastierino.cancella() : tastierino.carattere(modelData)
            Accessible.name: modelData === "⌫" ? qsTr("Cancella") : modelData
        }
    }
}
