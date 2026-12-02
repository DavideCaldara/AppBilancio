pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Scelta dello strumento di un trasferimento: «nessuno» (solo conto investimenti)
// oppure uno degli strumenti, con l'indicazione se è esterno.
RowLayout {
    id: scelta

    // Voci: { idStrumento, nome, esterno }
    property var strumenti: []
    property var strumentoId: 0

    signal scelto(var idStrumento)

    readonly property var voci: {
        const elenco = [{ idStrumento: 0, nome: qsTr("Nessuno (solo conto investimenti)") }]
        for (let i = 0; i < strumenti.length; ++i)
            elenco.push({
                idStrumento: strumenti[i].idStrumento,
                nome: strumenti[i].nome + (strumenti[i].esterno ? qsTr(" · esterno") : "")
            })
        return elenco
    }

    Label { text: qsTr("Strumento"); color: Stile.testoSecondario }
    Tendina {
        Layout.fillWidth: true
        model: scelta.voci
        textRole: "nome"
        valueRole: "idStrumento"
        currentIndex: Math.max(0, indexOfValue(scelta.strumentoId))
        onActivated: scelta.scelto(currentValue)
    }
}
