pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

// Cerchio della categoria nel suo colore: la sua icona se ne ha una, altrimenti
// l'iniziale del nome; i trasferimenti hanno l'icona delle due frecce.
Rectangle {
    id: cerchio

    property string tipo
    property string categoria
    property string colore
    property string icona

    readonly property color coloreBase: tipo === "trasferimento" ? Stile.trasferimento
                                      : (colore.length > 0 ? colore : Stile.testoSecondario)
    readonly property string iconaMostrata: tipo === "trasferimento" ? "trasferimento" : icona

    implicitWidth: 38
    implicitHeight: 38
    radius: width / 2
    color: Stile.velato(coloreBase)

    Label {
        anchors.centerIn: parent
        visible: cerchio.iconaMostrata.length === 0
        text: cerchio.categoria.length > 0 ? cerchio.categoria.charAt(0).toUpperCase() : "?"
        font.pixelSize: Math.round(cerchio.width * 0.4)
        font.bold: true
        color: Stile.tinta(cerchio.coloreBase)
    }
    Icona {
        anchors.centerIn: parent
        visible: cerchio.iconaMostrata.length > 0
        width: Math.round(cerchio.width * 0.53)
        height: width
        nome: cerchio.iconaMostrata
        colore: Stile.tinta(cerchio.coloreBase)
    }
}
