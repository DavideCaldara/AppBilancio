import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Scelta tra poche opzioni: capsula tenue con l'opzione attiva in evidenza.
Rectangle {
    id: scelta

    property var etichette: []
    property int indice: 0
    signal scelto(int indice)

    implicitHeight: 48
    radius: height / 2
    color: Stile.tenue

    RowLayout {
        anchors.fill: parent
        anchors.margins: 4
        spacing: 4

        Repeater {
            model: scelta.etichette

            delegate: AbstractButton {
                id: opzione
                required property int index
                required property string modelData
                readonly property bool attiva: scelta.indice === index

                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1
                onClicked: scelta.scelto(index)

                background: Rectangle {
                    radius: height / 2
                    color: opzione.attiva ? Stile.superficie : "transparent"
                }
                contentItem: Label {
                    text: opzione.modelData
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                    font.pixelSize: 14
                    font.bold: opzione.attiva
                    color: opzione.attiva ? Stile.accento : Stile.testoSecondario
                }
            }
        }
    }
}
