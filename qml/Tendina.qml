pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

// Menu a tendina dello stile dell'app, coordinato con CampoTesto.
ComboBox {
    id: tendina

    Material.containerStyle: Material.Filled

    background: Rectangle {
        implicitHeight: 56
        radius: Stile.raggioCampo
        color: Stile.tenue
        border.width: tendina.activeFocus ? 2 : 0
        border.color: Stile.accento
        opacity: tendina.enabled ? 1 : 0.5
    }
}
