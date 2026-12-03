pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

// Pulsante con un'icona disegnata (vedi Icona.qml) invece di un simbolo di
// testo come ✕ o ⋮, che il font di Android può non avere.
ToolButton {
    id: pulsante

    property string nomeIcona
    property color coloreIcona: Stile.testoSecondario
    property real dimensioneIcona: 18
    // Spiegazione: tooltip su desktop e nome per l'accessibilità.
    property string aiuto

    Accessible.name: aiuto
    ToolTip.visible: hovered && aiuto.length > 0
    ToolTip.text: aiuto

    contentItem: Item {
        Icona {
            anchors.centerIn: parent
            width: pulsante.dimensioneIcona
            height: pulsante.dimensioneIcona
            nome: pulsante.nomeIcona
            colore: pulsante.coloreIcona
        }
    }
}
