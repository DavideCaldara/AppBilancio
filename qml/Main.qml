import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Guscio dell'app: barra inferiore su telefono, barra laterale su desktop.
ApplicationWindow {
    id: finestra

    required property StatoViewModel stato
    required property HomeViewModel home

    readonly property bool largo: width >= Stile.larghezzaDesktop
    property int sezione: 0
    readonly property var sezioni: [
        qsTr("Movimenti"), qsTr("Statistiche"), qsTr("Ricorrenti"), qsTr("Investimenti"), qsTr("Impostazioni")
    ]

    width: 1024
    height: 720
    minimumWidth: 320
    minimumHeight: 480
    visible: true
    title: qsTr("Bilancio")

    Material.theme: Material.System
    Material.primary: Material.Teal
    Material.accent: Material.Teal

    StackView {
        id: pila
        anchors.fill: parent
        initialItem: guscio
    }

    Component {
        id: guscio

        RowLayout {
            spacing: 0

            // Barra laterale (desktop)
            Pane {
                visible: finestra.largo
                Layout.fillHeight: true
                Layout.preferredWidth: 220
                padding: 0
                Material.background: Stile.superficie

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 2

                    Label {
                        Layout.margins: 20
                        text: qsTr("Bilancio")
                        font.pixelSize: 22
                        font.bold: true
                    }

                    Repeater {
                        model: finestra.sezioni
                        delegate: ItemDelegate {
                            required property int index
                            required property string modelData
                            Layout.fillWidth: true
                            text: modelData
                            highlighted: finestra.sezione === index
                            onClicked: finestra.sezione = index
                        }
                    }

                    Item { Layout.fillHeight: true }
                }
            }

            StackLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: finestra.sezione

                PaginaMovimenti {
                    home: finestra.home
                    largo: finestra.largo
                }
                PaginaSegnaposto { titolo: qsTr("Statistiche"); tappa: "M6" }
                PaginaSegnaposto { titolo: qsTr("Ricorrenti"); tappa: "M7" }
                PaginaSegnaposto { titolo: qsTr("Investimenti"); tappa: "M8" }
                PaginaImpostazioni { stato: finestra.stato }
            }
        }
    }

    // Barra inferiore (telefono), nascosta quando è aperta una schermata sopra il guscio.
    footer: TabBar {
        visible: !finestra.largo && pila.depth === 1
        currentIndex: finestra.sezione
        onCurrentIndexChanged: finestra.sezione = currentIndex

        Repeater {
            model: finestra.sezioni
            delegate: TabButton {
                required property string modelData
                text: modelData
                font.pixelSize: 12
                width: implicitWidth
            }
        }
    }
}
