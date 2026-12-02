pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Sezione non ancora realizzata: indica in quale tappa arriverà.
Page {
    id: pagina

    property string titolo
    property string tappa

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width - 32, 360)
        spacing: 8

        Label {
            Layout.fillWidth: true
            text: pagina.titolo
            font.pixelSize: 22
            font.bold: true
            horizontalAlignment: Text.AlignHCenter
        }
        Label {
            Layout.fillWidth: true
            text: qsTr("Questa sezione arriva con la tappa %1.").arg(pagina.tappa)
            color: Stile.testoSecondario
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }
    }
}
