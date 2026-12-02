pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

// Campo di testo dello stile dell'app: riquadro tenue arrotondato, etichetta
// che sale all'interno, bordo d'accento quando ha il fuoco.
TextField {
    id: campo

    // Segnaposto fisso al posto dell'etichetta che sale (per gli importi):
    // resta allineato al testo e sparisce appena si scrive.
    property string segnaposto

    Material.containerStyle: segnaposto.length > 0 ? Material.Outlined : Material.Filled

    background: Rectangle {
        implicitHeight: 56
        radius: Stile.raggioCampo
        color: Stile.tenue
        // Un campo in sola lettura (importo composto col tastierino) non mostra il fuoco.
        border.width: campo.activeFocus && !campo.readOnly ? 2 : 0
        border.color: Stile.accento
        opacity: campo.enabled ? 1 : 0.5
    }

    Label {
        anchors.fill: parent
        anchors.leftMargin: campo.leftPadding
        anchors.rightMargin: campo.rightPadding
        visible: campo.segnaposto.length > 0 && campo.text.length === 0
        text: campo.segnaposto
        font: campo.font
        horizontalAlignment: campo.horizontalAlignment
        verticalAlignment: Text.AlignVCenter
        color: Stile.testoSecondario
        opacity: 0.6
    }
}
