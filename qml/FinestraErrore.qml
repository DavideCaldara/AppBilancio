pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Mostrata quando il database non si apre: senza dati l'app non può partire.
ApplicationWindow {
    id: finestra

    required property string messaggio

    width: 480
    height: 320
    visible: true
    title: qsTr("Bilancio")
    Material.theme: Material.System

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 12

        Label {
            text: qsTr("Impossibile avviare Bilancio")
            font.pixelSize: 20
            font.bold: true
        }
        Label {
            Layout.fillWidth: true
            text: finestra.messaggio
            wrapMode: Text.WordWrap
        }
        Item { Layout.fillHeight: true }
    }
}
