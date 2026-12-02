import QtQuick
import QtQuick.Controls

// Cerchio con l'iniziale della categoria nel suo colore; i trasferimenti hanno un'icona.
Rectangle {
    id: icona

    property string tipo
    property string categoria
    property string colore

    readonly property color coloreBase: tipo === "trasferimento" ? Stile.trasferimento
                                      : (colore.length > 0 ? colore : Stile.testoSecondario)

    implicitWidth: 38
    implicitHeight: 38
    radius: width / 2
    color: Stile.velato(coloreBase)

    Label {
        anchors.centerIn: parent
        visible: icona.tipo !== "trasferimento"
        text: icona.categoria.length > 0 ? icona.categoria.charAt(0).toUpperCase() : "?"
        font.pixelSize: 15
        font.bold: true
        color: Stile.tinta(icona.coloreBase)
    }
    Icona {
        anchors.centerIn: parent
        visible: icona.tipo === "trasferimento"
        width: 20
        height: 20
        nome: "trasferimento"
        colore: Stile.tinta(icona.coloreBase)
    }
}
