import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: finestra
    width: 420
    height: 760
    visible: true
    title: qsTr("Bilancio")

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width - 32, 360)
        spacing: 12

        Label {
            Layout.fillWidth: true
            text: qsTr("Bilancio")
            font.pixelSize: 32
            font.bold: true
            horizontalAlignment: Text.AlignHCenter
        }

        Label {
            Layout.fillWidth: true
            text: qsTr("Finestra di prova della tappa M0")
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
        }

        Label {
            Layout.fillWidth: true
            text: qsTr("Piattaforma: %1").arg(Qt.platform.os)
            opacity: 0.7
            horizontalAlignment: Text.AlignHCenter
        }

        Button {
            id: pulsanteProva
            property int tocchi: 0
            Layout.alignment: Qt.AlignHCenter
            text: tocchi === 0 ? qsTr("Toccami") : qsTr("Toccato %n volte", "", tocchi)
            onClicked: tocchi++
        }
    }
}
