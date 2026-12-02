import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Una riga della lista: tocco per modificare, scorrimento a sinistra per eliminare.
SwipeDelegate {
    id: riga

    required property var idMovimento
    required property string descrizione
    required property string categoria
    required property string gruppo
    required property string colore
    required property string icona
    required property string tipo
    required property string importo
    required property int segno
    required property bool esclusa
    required property bool rimborso
    required property string infoRimborso
    required property string nota
    property bool largo: false
    // Posizione nel blocco del giorno: arrotonda gli angoli in cima e in fondo.
    property bool primoDelGiorno: true
    property bool ultimoDelGiorno: true
    // Rientro dai bordi della lista: sposta lo sfondo, non la larghezza della riga.
    property int rientro: 0

    signal apri(var idMovimento)
    signal elimina(var idMovimento)

    readonly property color coloreImporto: Stile.coloreImporto(tipo, segno)
    readonly property string dettagli: {
        const parti = []
        if (!largo && categoria.length > 0)
            parti.push(categoria)
        if (esclusa)
            parti.push(qsTr("esclusa dalle statistiche"))
        if (infoRimborso.length > 0)
            parti.push(infoRimborso)
        return parti.join(" · ")
    }

    readonly property int raggioSopra: primoDelGiorno ? Stile.raggioRiquadro : 0
    readonly property int raggioSotto: ultimoDelGiorno ? Stile.raggioRiquadro : 0

    leftPadding: rientro + 14
    rightPadding: rientro + 16
    topPadding: primoDelGiorno ? 12 : 8
    bottomPadding: ultimoDelGiorno ? 12 : 8
    onClicked: apri(idMovimento)
    swipe.onCompleted: elimina(idMovimento)

    // Il rientro sta dentro lo sfondo: lo SwipeDelegate sposta lo sfondo
    // durante lo scorrimento e ne ignorerebbe i margini.
    background: Item {
        Rectangle {
            anchors.fill: parent
            anchors.leftMargin: riga.rientro
            anchors.rightMargin: riga.rientro
            color: riga.pressed ? Stile.tenue : Stile.superficie
            topLeftRadius: riga.raggioSopra
            topRightRadius: riga.raggioSopra
            bottomLeftRadius: riga.raggioSotto
            bottomRightRadius: riga.raggioSotto
        }
    }

    contentItem: RowLayout {
        spacing: 12

        IconaCategoria {
            Layout.alignment: Qt.AlignVCenter
            tipo: riga.tipo
            categoria: riga.categoria
            colore: riga.colore
            icona: riga.icona
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.preferredWidth: 3
            spacing: 0
            Label {
                Layout.fillWidth: true
                text: riga.descrizione
                elide: Text.ElideRight
                font.pixelSize: 15
            }
            Label {
                Layout.fillWidth: true
                visible: text.length > 0
                text: riga.dettagli
                elide: Text.ElideRight
                font.pixelSize: 12
                color: Stile.testoSecondario
            }
        }

        // Su desktop la categoria ha una colonna propria («tabella più ricca»).
        Label {
            visible: riga.largo
            Layout.fillWidth: true
            Layout.preferredWidth: 2
            text: riga.categoria + (riga.gruppo.length > 0 ? "  ·  " + riga.gruppo : "")
            elide: Text.ElideRight
            color: Stile.testoSecondario
        }

        Label {
            text: riga.importo
            font.pixelSize: 15
            font.bold: true
            color: riga.coloreImporto
            opacity: riga.esclusa ? 0.6 : 1.0
        }
    }

    swipe.right: Rectangle {
        x: riga.rientro
        width: parent.width - 2 * riga.rientro
        height: parent.height
        color: Stile.pericolo
        topLeftRadius: riga.raggioSopra
        topRightRadius: riga.raggioSopra
        bottomLeftRadius: riga.raggioSotto
        bottomRightRadius: riga.raggioSotto

        Label {
            anchors.right: parent.right
            anchors.rightMargin: 24
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("Elimina")
            color: "white"
            font.bold: true
        }
    }
}
