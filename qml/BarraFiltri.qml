pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Ricerca testuale e filtro per categoria della lista dei movimenti.
ColumnLayout {
    id: barra

    required property HomeViewModel home
    property bool largo: false

    spacing: 4

    function attivaRicerca() {
        ricerca.forceActiveFocus()
    }

    GridLayout {
        Layout.fillWidth: true
        columns: barra.largo ? 2 : 1
        columnSpacing: 12
        rowSpacing: 0

        CampoTesto {
            id: ricerca
            Layout.fillWidth: true
            text: barra.home.testoRicerca
            onTextEdited: barra.home.testoRicerca = text
            inputMethodHints: Qt.ImhNoPredictiveText
            leftPadding: 46
            rightPadding: azzeraRicerca.visible ? azzeraRicerca.width + 8 : 20
            Material.containerStyle: Material.Outlined

            // Ricerca a capsula con la lente.
            background: Rectangle {
                implicitHeight: 48
                radius: height / 2
                color: Stile.tenue
                border.width: ricerca.activeFocus ? 2 : 0
                border.color: Stile.accento
            }
            Icona {
                anchors.left: parent.left
                anchors.leftMargin: 16
                anchors.verticalCenter: parent.verticalCenter
                width: 20
                height: 20
                nome: "cerca"
            }
            // Segnaposto fisso dentro la capsula (quello del Material salirebbe sul bordo).
            Label {
                anchors.left: parent.left
                anchors.leftMargin: ricerca.leftPadding
                anchors.verticalCenter: parent.verticalCenter
                visible: ricerca.text.length === 0
                text: qsTr("Cerca nei movimenti")
                color: Stile.testoSecondario
            }

            ToolButton {
                id: azzeraRicerca
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                visible: ricerca.text.length > 0
                text: "✕"
                onClicked: barra.home.testoRicerca = ""
                ToolTip.visible: hovered
                ToolTip.text: qsTr("Cancella la ricerca")
            }
        }

        Tendina {
            id: categoria
            // Su desktop larghezza fissa accanto alla ricerca; capsula come la ricerca.
            Layout.fillWidth: !barra.largo
            Layout.preferredWidth: barra.largo ? 280 : -1
            Layout.topMargin: barra.largo ? 0 : 8
            Material.containerStyle: Material.Outlined
            background: Rectangle {
                implicitHeight: 48
                radius: height / 2
                color: Stile.tenue
                border.width: categoria.activeFocus ? 2 : 0
                border.color: Stile.accento
            }
            model: barra.home.opzioniFiltro
            textRole: "nome"
            valueRole: "id"
            // Ricalcolato anche quando arriva l'elenco, altrimenti resta vuota.
            currentIndex: count > 0 ? indexOfValue(barra.home.filtroCategoria) : -1
            displayText: currentIndex >= 0 ? currentText.trim() : qsTr("Tutte le categorie")
            onActivated: barra.home.filtroCategoria = currentValue
            onPressedChanged: if (pressed) barra.home.aggiornaOpzioniFiltro()

            delegate: ItemDelegate {
                required property var modelData
                required property int index
                width: ListView.view.width
                text: modelData.nome
                font.bold: modelData.gruppo
                highlighted: categoria.highlightedIndex === index
            }
        }
    }

    RowLayout {
        Layout.fillWidth: true
        visible: barra.home.filtroAttivo

        Label {
            Layout.fillWidth: true
            text: barra.home.riepilogoFiltro
            color: Stile.testoSecondario
            font.pixelSize: 13
            wrapMode: Text.WordWrap
        }
        CheckBox {
            visible: barra.home.testoRicerca.trim().length > 0
            text: qsTr("In tutti i mesi")
            checked: barra.home.cercaInTuttiIMesi
            onToggled: barra.home.cercaInTuttiIMesi = checked
        }
        Button {
            flat: true
            text: qsTr("Azzera filtri")
            font.capitalization: Font.MixedCase
            onClicked: barra.home.azzeraFiltri()
        }
    }
}
