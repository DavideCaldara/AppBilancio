import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Una riga della lista: tocco per modificare, scorrimento a sinistra per eliminare.
SwipeDelegate {
    id: riga

    required property var idMovimento
    required property string descrizione
    required property string categoria
    required property string gruppo
    required property string colore
    required property string tipo
    required property string importo
    required property int segno
    required property bool esclusa
    required property bool rimborso
    required property string infoRimborso
    required property string nota
    property bool largo: false

    signal apri(var idMovimento)
    signal elimina(var idMovimento)

    readonly property color coloreImporto: Stile.coloreImporto(tipo, segno)
    readonly property string dettagli: {
        const parti = []
        if (!largo && categoria.length > 0)
            parti.push(categoria)
        if (esclusa)
            parti.push(qsTr("esclusa dalle statistiche"))
        if (infoRimborso.length > 0)
            parti.push(infoRimborso)
        return parti.join(" · ")
    }

    leftPadding: 16
    rightPadding: 16
    onClicked: apri(idMovimento)
    swipe.onCompleted: elimina(idMovimento)

    contentItem: RowLayout {
        spacing: 12

        Rectangle {
            Layout.alignment: Qt.AlignVCenter
            width: 10
            height: 10
            radius: 5
            color: riga.tipo === "trasferimento" ? Stile.trasferimento
                 : (riga.colore.length > 0 ? riga.colore : Stile.testoSecondario)
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.preferredWidth: 3
            spacing: 0
            Label {
                Layout.fillWidth: true
                text: riga.descrizione
                elide: Text.ElideRight
                font.pixelSize: 15
            }
            Label {
                Layout.fillWidth: true
                visible: text.length > 0
                text: riga.dettagli
                elide: Text.ElideRight
                font.pixelSize: 12
                color: Stile.testoSecondario
            }
        }

        // Su desktop la categoria ha una colonna propria («tabella più ricca»).
        Label {
            visible: riga.largo
            Layout.fillWidth: true
            Layout.preferredWidth: 2
            text: riga.categoria + (riga.gruppo.length > 0 ? "  ·  " + riga.gruppo : "")
            elide: Text.ElideRight
            color: Stile.testoSecondario
        }

        Label {
            text: riga.importo
            font.pixelSize: 15
            font.bold: true
            color: riga.coloreImporto
            opacity: riga.esclusa ? 0.6 : 1.0
        }
    }

    swipe.right: Rectangle {
        width: parent.width
        height: parent.height
        color: Stile.pericolo

        Label {
            anchors.right: parent.right
            anchors.rightMargin: 24
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("Elimina")
            color: "white"
            font.bold: true
        }
    }
}
