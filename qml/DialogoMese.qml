pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Scelta rapida del mese: anno con le frecce e griglia dei dodici mesi.
Dialog {
    id: dialogo

    // Mese mostrato, come data ISO di un suo giorno «AAAA-MM-GG».
    property string meseIso
    // Emesso con il primo giorno del mese scelto.
    signal scelto(string dataIso)

    property int anno: 2026
    readonly property int annoMostrato: parseInt(meseIso.substring(0, 4))
    readonly property int meseMostrato: parseInt(meseIso.substring(5, 7))
    readonly property date oggi: new Date()

    title: qsTr("Scegli il mese")
    modal: true
    standardButtons: Dialog.Cancel
    anchors.centerIn: Overlay.overlay
    width: Math.min(360, (Overlay.overlay ? Overlay.overlay.width : 360) - 32)

    onAboutToShow: anno = annoMostrato

    ColumnLayout {
        anchors.fill: parent
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            ToolButton {
                text: "‹"
                font.pixelSize: 22
                onClicked: dialogo.anno--
                ToolTip.visible: hovered
                ToolTip.text: qsTr("Anno precedente")
            }
            Label {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: 18
                font.bold: true
                text: dialogo.anno
            }
            ToolButton {
                text: "›"
                font.pixelSize: 22
                onClicked: dialogo.anno++
                ToolTip.visible: hovered
                ToolTip.text: qsTr("Anno successivo")
            }
        }

        GridLayout {
            Layout.fillWidth: true
            columns: 3
            rowSpacing: 4
            columnSpacing: 4

            Repeater {
                model: 12
                delegate: Button {
                    required property int index
                    readonly property int mese: index + 1
                    readonly property bool mostrato: dialogo.anno === dialogo.annoMostrato && mese === dialogo.meseMostrato
                    readonly property bool diOggi: dialogo.anno === dialogo.oggi.getFullYear() && index === dialogo.oggi.getMonth()

                    Layout.fillWidth: true
                    flat: !mostrato
                    highlighted: mostrato
                    font.bold: diOggi
                    text: {
                        const nome = Qt.locale().standaloneMonthName(index, Locale.ShortFormat)
                        return nome.charAt(0).toUpperCase() + nome.slice(1)
                    }
                    onClicked: {
                        dialogo.scelto(dialogo.anno + "-" + (mese < 10 ? "0" : "") + mese + "-01")
                        dialogo.close()
                    }
                }
            }
        }
    }
}
