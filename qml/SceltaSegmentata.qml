pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Scelta tra poche opzioni: capsula tenue con l'opzione attiva in evidenza;
// la capsula bianca scivola fino all'opzione scelta.
Rectangle {
    id: scelta

    property var etichette: []
    property int indice: 0
    signal scelto(int indice)

    readonly property int margine: 4
    readonly property real larghezzaOpzione: etichette.length > 0
        ? (width - 2 * margine - (etichette.length - 1) * margine) / etichette.length : 0

    implicitHeight: 48
    radius: height / 2
    color: Stile.tenue

    Rectangle {
        visible: scelta.indice >= 0 && scelta.indice < scelta.etichette.length
        x: scelta.margine + scelta.indice * (scelta.larghezzaOpzione + scelta.margine)
        y: scelta.margine
        width: scelta.larghezzaOpzione
        height: scelta.height - 2 * scelta.margine
        radius: height / 2
        color: Stile.superficie
        Behavior on x { NumberAnimation { duration: 220; easing.type: Easing.OutCubic } }
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: scelta.margine
        spacing: scelta.margine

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

                contentItem: Label {
                    text: opzione.modelData
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                    font.pixelSize: 14
                    font.bold: opzione.attiva
                    color: opzione.attiva ? Stile.accento : Stile.testoSecondario
                    Behavior on color { ColorAnimation { duration: 180 } }
                }
            }
        }
    }
}
