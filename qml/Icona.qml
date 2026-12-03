pragma ComponentBehavior: Bound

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
        piu: "M12 5v14 M5 12h14",
        spunta: "M5 12.5l4.5 4.5L19 7.5",
        giu: "M6 9.5l6 6 6-6",
        chiudi: "M6.5 6.5l11 11 M17.5 6.5l-11 11",
        puntiniVerticali: "M12 4.5a1.5 1.5 0 1 0 0 3a1.5 1.5 0 1 0 0-3 M12 10.5a1.5 1.5 0 1 0 0 3a1.5 1.5 0 1 0 0-3 M12 16.5a1.5 1.5 0 1 0 0 3a1.5 1.5 0 1 0 0-3",
        cancella: "M9 5h10a2 2 0 0 1 2 2v10a2 2 0 0 1-2 2H9l-6.5-7z M12 9.5l5 5 M17 9.5l-5 5",
        griglia: "M5 4h4a1 1 0 0 1 1 1v4a1 1 0 0 1-1 1H5a1 1 0 0 1-1-1V5a1 1 0 0 1 1-1z M15 4h4a1 1 0 0 1 1 1v4a1 1 0 0 1-1 1h-4a1 1 0 0 1-1-1V5a1 1 0 0 1 1-1z M5 14h4a1 1 0 0 1 1 1v4a1 1 0 0 1-1 1H5a1 1 0 0 1-1-1v-4a1 1 0 0 1 1-1z M15 14h4a1 1 0 0 1 1 1v4a1 1 0 0 1-1 1h-4a1 1 0 0 1-1-1v-4a1 1 0 0 1 1-1z",

        // --- Icone delle categorie (l'elenco valido è in ServizioCategorie::iconeDisponibili)
        carrello: "M3 4h2.5l2.2 10.5h10.6l2-7.5H6.4 M8.5 19.5a1.5 1.5 0 1 0 3 0a1.5 1.5 0 1 0-3 0 M15.5 19.5a1.5 1.5 0 1 0 3 0a1.5 1.5 0 1 0-3 0",
        posate: "M7 3v6a2 2 0 0 0 4 0V3 M9 11v10 M17 21V3c-2 1.5-3.5 4-3.5 8h3.5",
        pizza: "M12 21L3.5 7a16 16 0 0 1 17 0z M9 10h.01 M14.5 11.5h.01 M11.5 15.5h.01",
        caffe: "M4 9h12v4.5a5.5 5.5 0 0 1-5.5 5.5h-1A5.5 5.5 0 0 1 4 13.5z M16 10.5h1.5a2.5 2.5 0 0 1 0 5H16 M8 3.5v2.5 M12 3.5v2.5",
        auto: "M4 16.5V13l2-5.2A2 2 0 0 1 7.9 6.5h8.2a2 2 0 0 1 1.9 1.3L20 13v3.5z M4 13h16 M7 16.5v2 M17 16.5v2 M7.5 10h.01 M16.5 10h.01",
        carburante: "M5 21V5a2 2 0 0 1 2-2h6a2 2 0 0 1 2 2v16 M3 21h14 M5 10h10 M15 8l3 3v6.5a1.5 1.5 0 0 0 3 0V9.5l-3-3",
        parcheggio: "M6 3h12a3 3 0 0 1 3 3v12a3 3 0 0 1-3 3H6a3 3 0 0 1-3-3V6a3 3 0 0 1 3-3z M10 17V7h3.5a3 3 0 0 1 0 6H10",
        strada: "M8.5 3L5 21 M15.5 3L19 21 M12 4v3 M12 10.5v3 M12 17v3",
        documento: "M7 3h7l5 5v13H7z M14 3v5h5 M10 13h6 M10 17h6",
        bus: "M6 3h12a2 2 0 0 1 2 2v12H4V5a2 2 0 0 1 2-2z M4 11h16 M7 17v3 M17 17v3 M8 14h.01 M16 14h.01",
        treno: "M7 3h10a3 3 0 0 1 3 3v8a3 3 0 0 1-3 3H7a3 3 0 0 1-3-3V6a3 3 0 0 1 3-3z M4 10h16 M8 13.5h.01 M16 13.5h.01 M8 17l-2 4 M16 17l2 4",
        aereo: "M10.5 13.5L3 10l18-7-7 18-3.5-7.5z M10.5 13.5L21 3",
        valigia: "M6 8h12a2 2 0 0 1 2 2v8a2 2 0 0 1-2 2H6a2 2 0 0 1-2-2v-8a2 2 0 0 1 2-2z M9 8V5.5A1.5 1.5 0 0 1 10.5 4h3A1.5 1.5 0 0 1 15 5.5V8 M8 12v4 M16 12v4",
        casa: "M3 11l9-7 9 7 M5 9.5V20h14V9.5 M10 20v-6h4v6",
        fulmine: "M13 2L4 14h7l-1 8 9-12h-7z",
        wifi: "M2 9a15 15 0 0 1 20 0 M5 12.5a10 10 0 0 1 14 0 M8.5 16a5 5 0 0 1 7 0 M12 19.5h.01",
        divano: "M4 11V8a3 3 0 0 1 3-3h10a3 3 0 0 1 3 3v3 M2 13a2 2 0 0 1 4 0v2h12v-2a2 2 0 0 1 4 0v5H2z M5 18v2 M19 18v2",
        lampadina: "M9 18h6 M10 21h4 M12 3a6 6 0 0 0-3.5 10.9c.6.5 1 1.2 1 2.1h5c0-.9.4-1.6 1-2.1A6 6 0 0 0 12 3z",
        banca: "M3 9l9-5 9 5 M5 10v8 M9.5 10v8 M14.5 10v8 M19 10v8 M3 21h18",
        percentuale: "M19 5L5 19 M6.5 9a2.5 2.5 0 1 0 0-5 2.5 2.5 0 0 0 0 5z M17.5 20a2.5 2.5 0 1 0 0-5 2.5 2.5 0 0 0 0 5z",
        scudo: "M12 3l8 3v6c0 5-3.5 8-8 9-4.5-1-8-4-8-9V6z",
        telefono: "M8 2h8a2 2 0 0 1 2 2v16a2 2 0 0 1-2 2H8a2 2 0 0 1-2-2V4a2 2 0 0 1 2-2z M11 18h2",
        musica: "M9 18V5l12-2v13 M9 18a3 3 0 1 1-6 0 3 3 0 0 1 6 0z M21 16a3 3 0 1 1-6 0 3 3 0 0 1 6 0z",
        film: "M5 4h14a1 1 0 0 1 1 1v14a1 1 0 0 1-1 1H5a1 1 0 0 1-1-1V5a1 1 0 0 1 1-1z M8 4v16 M16 4v16 M4 9h4 M4 15h4 M16 9h4 M16 15h4",
        gioco: "M7 8h10a5 5 0 0 1 4.8 6.3l-.6 2.2a2.5 2.5 0 0 1-4.2 1.1L15 16H9l-2 1.6a2.5 2.5 0 0 1-4.2-1.1l-.6-2.2A5 5 0 0 1 7 8z M8 10.5v3 M6.5 12h3 M15.5 11h.01 M17.5 13h.01",
        biglietto: "M3 7a2 2 0 0 1 2-2h14a2 2 0 0 1 2 2v2.5a2.5 2.5 0 0 0 0 5V17a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-2.5a2.5 2.5 0 0 0 0-5z M14 5v2 M14 11v2 M14 17v2",
        albero: "M12 2l6 8h-3l4 6H5l4-6H6z M12 16v6",
        sport: "M6 7v10 M18 7v10 M3 9.5v5 M21 9.5v5 M6 12h12",
        libro: "M4 5a2 2 0 0 1 2-2h13v15H6a2 2 0 0 0-2 2z M4 20a2 2 0 0 0 2 2h13v-4",
        regalo: "M4 9h16v4H4z M5 13v8h14v-8 M12 9v12 M12 9C10 4 6.5 5 7.5 7.5 8 9 12 9 12 9z M12 9c2-5 5.5-4 4.5-1.5C16 9 12 9 12 9z",
        persone: "M9 11a3.5 3.5 0 1 0 0-7 3.5 3.5 0 0 0 0 7z M2 20a7 7 0 0 1 14 0 M16 4.5a3.5 3.5 0 0 1 0 6.5 M22 20a7 7 0 0 0-4-6.3",
        cuore: "M12 20s-8-4.6-8-10.5A4.5 4.5 0 0 1 12 7a4.5 4.5 0 0 1 8 2.5C20 15.4 12 20 12 20z",
        zampa: "M12 13c-3 0-5 3-5 5a2 2 0 0 0 2.5 2c1-.3 1.6-.5 2.5-.5s1.5.2 2.5.5A2 2 0 0 0 17 18c0-2-2-5-5-5z M4 10.5a1.8 2.3 0 1 0 3.6 0a1.8 2.3 0 1 0-3.6 0 M7.7 6.5a1.8 2.3 0 1 0 3.6 0a1.8 2.3 0 1 0-3.6 0 M12.7 6.5a1.8 2.3 0 1 0 3.6 0a1.8 2.3 0 1 0-3.6 0 M16.4 10.5a1.8 2.3 0 1 0 3.6 0a1.8 2.3 0 1 0-3.6 0",
        maglietta: "M8 3L3 6l2 4 2-1v12h10V9l2 1 2-4-5-3a3 3 0 0 1-8 0z",
        pacco: "M3 7.5L12 3l9 4.5v9L12 21l-9-4.5z M3 7.5l9 4.5 9-4.5 M12 12v9 M7.5 5.2l9 4.6",
        salute: "M12 20s-8-4.6-8-10.5A4.5 4.5 0 0 1 12 7a4.5 4.5 0 0 1 8 2.5C20 15.4 12 20 12 20z M7.5 12.5h2l1.5-2.5 2 5 1.5-2.5h2",
        pillola: "M10.5 3.5a5 5 0 0 1 7 7l-7 7a5 5 0 0 1-7-7z M8.5 8.5l7 7",
        cura: "M12 3l1.8 5.2L19 10l-5.2 1.8L12 17l-1.8-5.2L5 10l5.2-1.8z M18.5 15.5l.8 2.2 2.2.8-2.2.8-.8 2.2-.8-2.2-2.2-.8 2.2-.8z",
        stipendio: "M5 7h14a2 2 0 0 1 2 2v9a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2V9a2 2 0 0 1 2-2z M8.5 7V5a1 1 0 0 1 1-1h5a1 1 0 0 1 1 1v2 M3 12.5c6 2 12 2 18 0",
        rimborso: "M9 14L4 9l5-5 M4 9h11a5 5 0 0 1 0 10h-3",
        etichetta: "M3 12V4h8l10 10-8 8z M7.5 8h.01",
        salvadanaio: "M5 12.5C5 9.2 8.1 6.5 12 6.5c1.5 0 2.9.4 4 1L18 5.5v3.3c.7.7 1.2 1.5 1.4 2.2H21v3.5h-1.8c-.5 1-1.2 1.8-2.2 2.4V20h-3v-1.6h-4V20H7v-3.3C5.8 15.6 5 14.1 5 12.5z M10 9.5h3.5 M16 11.5h.01 M5.2 11.5C3.8 11.5 3 10.6 3 9.5",
        monete: "M3 7c0-1.7 2.7-3 6-3s6 1.3 6 3-2.7 3-6 3-6-1.3-6-3z M3 7v4c0 1.7 2.7 3 6 3 M3 11v4c0 1.7 2.7 3 6 3 M15 7v2 M11 14c0-1.7 2.2-3 5-3s5 1.3 5 3-2.2 3-5 3-5-1.3-5-3z M11 14v4c0 1.7 2.2 3 5 3s5-1.3 5-3v-4",
        domanda: "M12 21a9 9 0 1 0 0-18 9 9 0 0 0 0 18z M9.5 9.5a2.5 2.5 0 1 1 3.8 2.1c-.8.5-1.3 1.1-1.3 2 M12 17h.01",
        puntini: "M4.5 12a1.5 1.5 0 1 0 3 0a1.5 1.5 0 1 0-3 0 M10.5 12a1.5 1.5 0 1 0 3 0a1.5 1.5 0 1 0-3 0 M16.5 12a1.5 1.5 0 1 0 3 0a1.5 1.5 0 1 0-3 0"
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
