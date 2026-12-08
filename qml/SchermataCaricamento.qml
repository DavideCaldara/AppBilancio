pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import QtQuick.Shapes

// Schermata di caricamento all'avvio: logo del portafoglio animato, puntini
// pulsanti e dissolvenza verso l'interfaccia appena pronta.
Rectangle {
    id: radice

    // Rimane visibile finché attiva è true, poi sfuma e si disattiva.
    property bool attiva: true

    color: Stile.sfondo
    opacity: attiva ? 1 : 0
    visible: opacity > 0

    Behavior on opacity {
        NumberAnimation { duration: 280; easing.type: Easing.OutCubic }
    }

    // Impedisce tocchi o clic sulle pagine sottostanti durante il caricamento.
    MouseArea {
        anchors.fill: parent
        enabled: radice.attiva
    }

    component PuntoCaricamento: Rectangle {
        id: punto
        property int ritardo: 0

        width: 8
        height: 8
        radius: 4
        color: Stile.accento
        opacity: 0.35
        scale: 0.7

        SequentialAnimation {
            running: radice.visible
            loops: Animation.Infinite

            PauseAnimation { duration: punto.ritardo }
            ParallelAnimation {
                NumberAnimation { target: punto; property: "scale"; from: 0.7; to: 1.15; duration: 420; easing.type: Easing.InOutSine }
                NumberAnimation { target: punto; property: "opacity"; from: 0.35; to: 1.0; duration: 420; easing.type: Easing.InOutSine }
            }
            ParallelAnimation {
                NumberAnimation { target: punto; property: "scale"; from: 1.15; to: 0.7; duration: 420; easing.type: Easing.InOutSine }
                NumberAnimation { target: punto; property: "opacity"; from: 1.0; to: 0.35; duration: 420; easing.type: Easing.InOutSine }
            }
            PauseAnimation { duration: Math.max(0, 360 - punto.ritardo) }
        }
    }

    ColumnLayout {
        anchors.centerIn: parent
        spacing: 14

        // Logo del portafoglio con alone morbido e leggero respiro.
        Item {
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: 116
            Layout.preferredHeight: 116

            Rectangle {
                id: alone
                anchors.centerIn: parent
                width: 112
                height: 112
                radius: 56
                color: Stile.accentoTenue
                opacity: 0.45

                SequentialAnimation {
                    running: radice.visible
                    loops: Animation.Infinite

                    ParallelAnimation {
                        NumberAnimation { target: alone; property: "scale"; from: 0.92; to: 1.12; duration: 1100; easing.type: Easing.InOutSine }
                        NumberAnimation { target: alone; property: "opacity"; from: 0.35; to: 0.65; duration: 1100; easing.type: Easing.InOutSine }
                    }
                    ParallelAnimation {
                        NumberAnimation { target: alone; property: "scale"; from: 1.12; to: 0.92; duration: 1100; easing.type: Easing.InOutSine }
                        NumberAnimation { target: alone; property: "opacity"; from: 0.65; to: 0.35; duration: 1100; easing.type: Easing.InOutSine }
                    }
                }
            }

            Item {
                id: contenitoreLogo
                anchors.centerIn: parent
                width: 92
                height: 68

                property real spostamentoY: 0
                transform: Translate { y: contenitoreLogo.spostamentoY }

                SequentialAnimation {
                    running: radice.visible
                    loops: Animation.Infinite

                    ParallelAnimation {
                        NumberAnimation { target: contenitoreLogo; property: "scale"; from: 1.0; to: 1.04; duration: 1100; easing.type: Easing.InOutSine }
                        NumberAnimation { target: contenitoreLogo; property: "spostamentoY"; from: 0; to: -4; duration: 1100; easing.type: Easing.InOutSine }
                    }
                    ParallelAnimation {
                        NumberAnimation { target: contenitoreLogo; property: "scale"; from: 1.04; to: 1.0; duration: 1100; easing.type: Easing.InOutSine }
                        NumberAnimation { target: contenitoreLogo; property: "spostamentoY"; from: -4; to: 0; duration: 1100; easing.type: Easing.InOutSine }
                    }
                }

                // Tracciato del portafoglio su griglia 304×224 (origine 116,136 di portafoglio_2_scuro.svg).
                Shape {
                    width: 304
                    height: 224
                    preferredRendererType: Shape.CurveRenderer
                    transform: [
                        Translate { x: -116; y: -136 },
                        Scale { xScale: contenitoreLogo.width / 304; yScale: contenitoreLogo.height / 224 }
                    ]

                    // Patta superiore
                    ShapePath {
                        strokeWidth: 0
                        strokeColor: "transparent"
                        fillColor: Qt.alpha("#6ee7b7", 0.65)
                        PathSvg { path: "M176,136 H336 A26,26 0 0,1 362,162 V180 A26,26 0 0,1 336,206 H176 A26,26 0 0,1 150,180 V162 A26,26 0 0,1 176,136 Z" }
                    }

                    // Corpo del portafoglio
                    ShapePath {
                        strokeWidth: 0
                        strokeColor: "transparent"
                        fillGradient: LinearGradient {
                            x1: 116; y1: 168
                            x2: 396; y2: 360
                            GradientStop { position: 0.0; color: "#34d399" }
                            GradientStop { position: 1.0; color: "#059669" }
                        }
                        PathSvg { path: "M154,168 H358 A38,38 0 0,1 396,206 V322 A38,38 0 0,1 358,360 H154 A38,38 0 0,1 116,322 V206 A38,38 0 0,1 154,168 Z" }
                    }

                    // Fibbia laterale
                    ShapePath {
                        strokeWidth: 0
                        strokeColor: "transparent"
                        fillColor: Stile.scuro ? "#ecfdf5" : "#d1fae5"
                        PathSvg { path: "M356,230 H386 A34,34 0 0,1 420,264 A34,34 0 0,1 386,298 H356 A34,34 0 0,1 322,264 A34,34 0 0,1 356,230 Z" }
                    }

                    // Bottone della fibbia
                    ShapePath {
                        strokeWidth: 0
                        strokeColor: "transparent"
                        fillColor: "#059669"
                        PathSvg { path: "M356,251 A13,13 0 1,0 356,277 A13,13 0 1,0 356,251 Z" }
                    }
                }
            }
        }

        Label {
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("Bilancio")
            font.pixelSize: 22
            font.bold: true
        }

        Row {
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 2
            spacing: 8

            PuntoCaricamento { ritardo: 0 }
            PuntoCaricamento { ritardo: 180 }
            PuntoCaricamento { ritardo: 360 }
        }

        Label {
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("Caricamento…")
            font.pixelSize: 13
            color: Stile.testoSecondario
        }
    }
}
