pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

// Gruppo di impostazioni: riquadro arrotondato con il titolo all'interno.
GroupBox {
    id: gruppo

    padding: 18
    topPadding: 18 + titolo.implicitHeight + 10

    label: Label {
        id: titolo
        x: gruppo.leftPadding
        y: 18
        width: gruppo.availableWidth
        text: gruppo.title
        font.pixelSize: 15
        font.bold: true
        elide: Text.ElideRight
    }

    background: Rectangle {
        radius: Stile.raggioRiquadro
        color: Stile.superficie
    }
}
