pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Tavolozza dei colori proposti, a pallini, più un colore personalizzato
// scelto con tinta e luminosità o scrivendo il codice «#rrggbb».
ColumnLayout {
    id: tavolozza
    property string scelto
    // Colori proposti, «#rrggbb».
    property list<string> colori
    signal scelta(string colore)
    property bool personalizzato: false
    readonly property bool sceltoProposto: tavolozza.colori.some(c => c.toLowerCase() === scelto.toLowerCase())
    spacing: 10

    Flow {
        Layout.fillWidth: true
        spacing: 10
        Repeater {
            model: tavolozza.colori
            delegate: AbstractButton {
                id: pallino
                required property string modelData
                width: 36
                height: 36
                onClicked: tavolozza.scelta(modelData)
                background: Rectangle {
                    radius: width / 2
                    color: pallino.modelData
                    border.width: pallino.modelData.toLowerCase() === tavolozza.scelto.toLowerCase() ? 3 : 0
                    border.color: Material.foreground
                }
            }
        }
        // Colore personalizzato: apre tinta e luminosità.
        AbstractButton {
            id: altro
            width: 36
            height: 36
            onClicked: tavolozza.personalizzato = !tavolozza.personalizzato
            ToolTip.visible: hovered
            ToolTip.text: qsTr("Colore personalizzato")
            background: Rectangle {
                radius: width / 2
                color: !tavolozza.sceltoProposto && tavolozza.scelto.length > 0 ? tavolozza.scelto : Stile.tenue
                border.width: !tavolozza.sceltoProposto && tavolozza.scelto.length > 0 ? 3 : 1
                border.color: !tavolozza.sceltoProposto && tavolozza.scelto.length > 0 ? Material.foreground : Stile.separatore
            }
            contentItem: Item {
                Icona {
                    anchors.centerIn: parent
                    visible: tavolozza.sceltoProposto || tavolozza.scelto.length === 0
                    width: 18
                    height: 18
                    nome: "piu"
                }
            }
        }
    }

    ColumnLayout {
        Layout.fillWidth: true
        visible: tavolozza.personalizzato
        spacing: 4

        property real tinta: 0.45
        property real luce: 0.45
        readonly property color colore: Qt.hsla(tinta, 0.75, luce, 1)
        id: libero

        Label { text: qsTr("Tinta"); color: Stile.testoSecondario; font.pixelSize: 12 }
        Slider {
            id: cursoreTinta
            Layout.fillWidth: true
            from: 0; to: 0.999
            value: libero.tinta
            onMoved: libero.tinta = value
            // Barra con tutte le tinte.
            background: Rectangle {
                x: cursoreTinta.leftPadding
                y: cursoreTinta.topPadding + cursoreTinta.availableHeight / 2 - height / 2
                width: cursoreTinta.availableWidth
                height: 8
                radius: 4
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0.0; color: Qt.hsla(0.0, 0.75, 0.5, 1) }
                    GradientStop { position: 0.17; color: Qt.hsla(0.17, 0.75, 0.5, 1) }
                    GradientStop { position: 0.33; color: Qt.hsla(0.33, 0.75, 0.5, 1) }
                    GradientStop { position: 0.5; color: Qt.hsla(0.5, 0.75, 0.5, 1) }
                    GradientStop { position: 0.67; color: Qt.hsla(0.67, 0.75, 0.5, 1) }
                    GradientStop { position: 0.83; color: Qt.hsla(0.83, 0.75, 0.5, 1) }
                    GradientStop { position: 1.0; color: Qt.hsla(0.999, 0.75, 0.5, 1) }
                }
            }
        }
        Label { text: qsTr("Luminosità"); color: Stile.testoSecondario; font.pixelSize: 12 }
        Slider {
            Layout.fillWidth: true
            from: 0.2; to: 0.75
            value: libero.luce
            onMoved: libero.luce = value
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            Rectangle {
                implicitWidth: 36
                implicitHeight: 36
                radius: 18
                color: libero.colore
            }
            CampoTesto {
                id: codice
                Layout.fillWidth: true
                placeholderText: qsTr("Codice #rrggbb")
                text: libero.colore.toString()
                inputMethodHints: Qt.ImhNoPredictiveText
            }
            Button {
                text: qsTr("Usa")
                highlighted: true
                onClicked: {
                    const testo = codice.text.trim()
                    tavolozza.scelta(/^#[0-9a-fA-F]{6}$/.test(testo) ? testo.toLowerCase() : libero.colore.toString())
                }
            }
        }
    }
}
