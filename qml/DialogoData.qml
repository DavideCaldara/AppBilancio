pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Scelta della data con un calendario mensile.
Dialog {
    id: dialogo

    // Data selezionata, ISO «AAAA-MM-GG».
    property string dataIso
    signal scelta(string dataIso)

    property int anno: 2026
    property int mese: 0 // 0 = gennaio, come in MonthGrid

    title: qsTr("Scegli la data")
    modal: true
    standardButtons: Dialog.Cancel
    anchors.centerIn: Overlay.overlay
    width: Math.min(360, (Overlay.overlay ? Overlay.overlay.width : 360) - 32)

    onAboutToShow: {
        const parti = dataIso.split("-")
        anno = parseInt(parti[0])
        mese = parseInt(parti[1]) - 1
    }

    function iso(data) {
        const due = n => (n < 10 ? "0" : "") + n
        return data.getFullYear() + "-" + due(data.getMonth() + 1) + "-" + due(data.getDate())
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 4

        RowLayout {
            Layout.fillWidth: true
            ToolButton {
                text: "‹"
                font.pixelSize: 22
                onClicked: { if (dialogo.mese === 0) { dialogo.mese = 11; dialogo.anno-- } else dialogo.mese-- }
            }
            Label {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                font.bold: true
                text: {
                    const nome = Qt.locale().standaloneMonthName(dialogo.mese)
                    return nome.charAt(0).toUpperCase() + nome.slice(1) + " " + dialogo.anno
                }
            }
            ToolButton {
                text: "›"
                font.pixelSize: 22
                onClicked: { if (dialogo.mese === 11) { dialogo.mese = 0; dialogo.anno++ } else dialogo.mese++ }
            }
        }

        DayOfWeekRow {
            Layout.fillWidth: true
            locale: Qt.locale()
        }

        MonthGrid {
            id: griglia
            Layout.fillWidth: true
            month: dialogo.mese
            year: dialogo.anno
            locale: Qt.locale()

            delegate: Label {
                id: giorno
                required property var model
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                opacity: model.month === griglia.month ? 1 : 0.35
                text: model.day
                font.bold: dialogo.iso(model.date) === dialogo.dataIso
                color: dialogo.iso(model.date) === dialogo.dataIso ? Stile.trasferimento : palette.text

                Rectangle {
                    anchors.centerIn: parent
                    width: 34
                    height: 34
                    radius: 17
                    color: "transparent"
                    border.width: dialogo.iso(giorno.model.date) === dialogo.dataIso ? 2 : 0
                    border.color: Stile.trasferimento
                }
            }

            onClicked: (data) => {
                dialogo.scelta(dialogo.iso(data))
                dialogo.close()
            }
        }
    }
}
