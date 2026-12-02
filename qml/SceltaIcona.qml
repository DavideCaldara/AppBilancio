pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Icone a disposizione (categorie e salvadanai), in una griglia che scorre;
// «nessuna» lascia l'iniziale del nome.
GridView {
    id: griglia
    property string colore
    property string scelta
    // Nomi delle icone tra cui scegliere.
    property list<string> icone
    signal sceltaFatta(string icona)

    // Una GridView non ha una misura naturale: senza, il dialogo la conterebbe a zero.
    implicitWidth: 300
    implicitHeight: 260
    clip: true
    cellWidth: 52
    cellHeight: 52
    model: [""].concat(Array.from(griglia.icone))
    ScrollIndicator.vertical: ScrollIndicator { }

    delegate: AbstractButton {
        id: casella
        required property string modelData
        width: 48
        height: 48
        onClicked: griglia.sceltaFatta(modelData)
        ToolTip.visible: hovered && modelData.length === 0
        ToolTip.text: qsTr("Nessuna icona")
        background: Rectangle {
            radius: width / 2
            color: "transparent"
            border.width: casella.modelData === griglia.scelta ? 2 : 0
            border.color: Stile.accento
        }
        contentItem: Item {
            IconaCategoria {
                anchors.centerIn: parent
                width: 38
                height: 38
                categoria: casella.modelData.length === 0 ? "—" : ""
                colore: griglia.colore
                icona: casella.modelData
            }
        }
    }
}
