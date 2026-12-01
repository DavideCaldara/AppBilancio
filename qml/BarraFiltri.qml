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

        TextField {
            id: ricerca
            Layout.fillWidth: true
            placeholderText: qsTr("Cerca nei movimenti")
            text: barra.home.testoRicerca
            onTextEdited: barra.home.testoRicerca = text
            inputMethodHints: Qt.ImhNoPredictiveText
            rightPadding: azzeraRicerca.visible ? azzeraRicerca.width + 8 : leftPadding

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

        ComboBox {
            id: categoria
            Layout.fillWidth: true
            Layout.preferredWidth: barra.largo ? 280 : -1
            model: barra.home.opzioniFiltro
            textRole: "nome"
            valueRole: "id"
            currentIndex: indexOfValue(barra.home.filtroCategoria)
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
