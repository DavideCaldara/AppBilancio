pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Scelta della categoria: le più usate in alto, poi i gruppi; toccando un
// gruppo si aprono solo le sue categorie.
ColumnLayout {
    id: componente

    required property ModelloCategorie modello
    property var categoriaId: 0
    signal scelta(var idCategoria)

    // Gruppo aperto: all'inizio quello della categoria componente.
    property var gruppoAperto: -1
    readonly property var gruppoDellaScelta: {
        for (const g of modello.gruppi)
            for (const c of g.categorie)
                if (c.idCategoria === categoriaId)
                    return g.idGruppo
        return -1
    }
    onGruppoDellaSceltaChanged: if (gruppoDellaScelta !== -1 && gruppoAperto === -1) gruppoAperto = gruppoDellaScelta
    Connections {
        target: componente.modello
        function onElenchiCambiati() { componente.gruppoAperto = componente.gruppoDellaScelta }
    }

    spacing: 8

    // Capsula di una categoria o di un gruppo, con il pallino del colore.
    component Capsula: Button {
        id: capsula
        property string colore
        property string icona          // solo categorie: al posto del pallino
        property bool attiva: false
        property bool marcata: false   // gruppo che contiene la categoria scelta
        // Solo gruppi: freccia disegnata (i simboli ▾/▴ mancano nel font di Android).
        property bool espandibile: false
        property bool aperta: false

        font.capitalization: Font.MixedCase
        font.bold: attiva || marcata
        Material.roundedScale: Material.FullScale
        Material.elevation: 0
        Material.background: attiva ? Stile.accento : Stile.tenue
        highlighted: attiva
        rightPadding: espandibile ? 36 : 14
        // Più compatta di un pulsante Material: le righe di capsule restano vicine.
        topInset: 2
        bottomInset: 2
        implicitHeight: 40

        leftPadding: icona.length > 0 ? 34 : 24

        Rectangle {
            visible: capsula.icona.length === 0
            anchors.left: parent.left
            anchors.leftMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            width: 7
            height: 7
            radius: 3.5
            color: capsula.attiva ? Stile.superficie : capsula.colore
        }
        Icona {
            visible: capsula.icona.length > 0
            anchors.left: parent.left
            anchors.leftMargin: 11
            anchors.verticalCenter: parent.verticalCenter
            width: 17
            height: 17
            nome: capsula.icona
            colore: capsula.attiva ? Stile.superficie : Stile.tinta(capsula.colore)
        }
        Icona {
            visible: capsula.espandibile
            anchors.right: parent.right
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            width: 16
            height: 16
            nome: "giu"
            colore: Stile.testoSecondario
            rotation: capsula.aperta ? 180 : 0
            Behavior on rotation { NumberAnimation { duration: 150; easing.type: Easing.OutCubic } }
        }
    }

    Label {
        visible: componente.modello.piuUsate.length > 0
        text: qsTr("Più usate")
        color: Stile.testoSecondario
        font.pixelSize: 13
    }
    Flow {
        Layout.fillWidth: true
        visible: componente.modello.piuUsate.length > 0
        spacing: 6
        Repeater {
            model: componente.modello.piuUsate
            delegate: Capsula {
                required property var modelData
                text: modelData.nome
                colore: modelData.colore
                icona: modelData.icona
                attiva: modelData.idCategoria === componente.categoriaId
                onClicked: componente.scelta(modelData.idCategoria)
                ToolTip.visible: hovered
                ToolTip.text: modelData.gruppo
                ToolTip.delay: 600
            }
        }
    }

    Label {
        Layout.topMargin: 4
        text: qsTr("Per gruppo")
        color: Stile.testoSecondario
        font.pixelSize: 13
    }
    Flow {
        Layout.fillWidth: true
        spacing: 6
        Repeater {
            model: componente.modello.gruppi
            delegate: Capsula {
                required property var modelData
                readonly property bool aperto: componente.gruppoAperto === modelData.idGruppo
                text: modelData.nome
                espandibile: true
                aperta: aperto
                colore: modelData.colore
                marcata: modelData.idGruppo === componente.gruppoDellaScelta
                Material.background: aperto ? Stile.accentoTenue : Stile.tenue
                onClicked: componente.gruppoAperto = aperto ? -1 : modelData.idGruppo
            }
        }
    }

    // Categorie del gruppo aperto.
    Rectangle {
        Layout.fillWidth: true
        visible: categorieAperte.count > 0
        implicitHeight: elencoAperto.implicitHeight + 24
        radius: Stile.raggioCampo
        color: Stile.superficie
        border.color: Stile.separatore

        Flow {
            id: elencoAperto
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 12
            spacing: 6
            Repeater {
                id: categorieAperte
                model: {
                    for (const g of componente.modello.gruppi)
                        if (g.idGruppo === componente.gruppoAperto)
                            return g.categorie
                    return []
                }
                delegate: Capsula {
                    required property var modelData
                    text: modelData.nome
                    colore: modelData.colore
                    icona: modelData.icona
                    attiva: modelData.idCategoria === componente.categoriaId
                    onClicked: componente.scelta(modelData.idCategoria)
                }
            }
        }
    }
}
