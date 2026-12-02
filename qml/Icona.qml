import QtQuick
import QtQuick.Shapes

// Icona a tratto disegnata da un tracciato SVG su una griglia 24×24.
Item {
    id: icona

    // Nome di una delle icone qui sotto.
    property string nome
    property color colore: Stile.testoSecondario
    property real spessore: 2

    readonly property var tracciati: ({
        movimenti: "M9 6h11 M9 12h11 M9 18h11 M4.5 6h.5 M4.5 12h.5 M4.5 18h.5",
        statistiche: "M11 3.5a8.5 8.5 0 1 0 9.5 9.5h-9.5z M14.5 3a7 7 0 0 1 6.5 6.5h-6.5z",
        ricorrenti: "M17 2.5l3 3-3 3 M4 11.5v-2a4 4 0 0 1 4-4h12 M7 21.5l-3-3 3-3 M20 12.5v2a4 4 0 0 1-4 4h-12",
        investimenti: "M3 17.5l6-6 4 4 8-8 M15 7.5h6v6",
        impostazioni: "M4 7h9 M17 7h3 M15 5v4 M4 17h3 M11 17h9 M9 15v4",
        trasferimento: "M7 7.5h12l-3.5-3.5 M17 16.5h-12l3.5 3.5",
        cerca: "M10.5 17.5a7 7 0 1 0 0-14 7 7 0 0 0 0 14z M15.5 15.5l5 5",
        piu: "M12 5v14 M5 12h14"
    })

    implicitWidth: 24
    implicitHeight: 24

    Shape {
        width: 24
        height: 24
        preferredRendererType: Shape.CurveRenderer
        transform: Scale { xScale: icona.width / 24; yScale: icona.height / 24 }

        ShapePath {
            strokeColor: icona.colore
            strokeWidth: icona.spessore
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin
            PathSvg { path: icona.tracciati[icona.nome] ?? "" }
        }
    }
}
