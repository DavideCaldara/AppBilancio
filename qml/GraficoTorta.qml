pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

// Grafico a ciambella disegnato con Canvas (nessuna libreria esterna).
// Ogni fetta: { nome, colore, frazione, importo, percentuale, gruppo }.
Item {
    id: torta

    property var fette: []
    // Indice di gruppo della fetta evidenziata, -1 se nessuna.
    property int selezionato: -1
    // Testi al centro quando nessuna fetta è evidenziata.
    property string titoloCentro
    property string valoreCentro

    signal sceltaFetta(int gruppo)

    implicitWidth: 280
    implicitHeight: 280

    readonly property real raggio: Math.min(width, height) / 2 - 6
    readonly property real spessore: raggio * 0.36

    function fettaSelezionata() {
        for (let i = 0; i < fette.length; ++i)
            if (fette[i].gruppo === selezionato)
                return fette[i]
        return null
    }

    // Quota del giro disegnata (0..1): a ogni nuovo insieme di fette la torta
    // si disegna girando da ore 12; evidenziare una fetta non la riavvia.
    property real progresso: 1
    NumberAnimation on progresso {
        id: animazione
        from: 0
        to: 1
        duration: 550
        easing.type: Easing.OutCubic
    }
    onProgressoChanged: tela.requestPaint()

    onFetteChanged: {
        animazione.restart()
        tela.requestPaint()
    }
    onSelezionatoChanged: tela.requestPaint()
    onWidthChanged: tela.requestPaint()
    onHeightChanged: tela.requestPaint()

    Canvas {
        id: tela
        anchors.fill: parent
        antialiasing: true

        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            const cx = width / 2
            const cy = height / 2
            const r = torta.raggio
            const interno = r - torta.spessore

            if (torta.fette.length === 0) {
                ctx.beginPath()
                ctx.arc(cx, cy, r, 0, 2 * Math.PI)
                ctx.arc(cx, cy, interno, 2 * Math.PI, 0, true)
                ctx.fillStyle = Stile.separatore
                ctx.fill()
                return
            }

            // Si parte da ore 12 in senso orario, fino alla quota animata.
            let inizio = -Math.PI / 2
            const limite = -Math.PI / 2 + torta.progresso * 2 * Math.PI
            for (let i = 0; i < torta.fette.length && inizio < limite; ++i) {
                const fetta = torta.fette[i]
                const fine = Math.min(inizio + fetta.frazione * 2 * Math.PI, limite)
                const evidenziata = fetta.gruppo === torta.selezionato
                const esterno = evidenziata ? r : r - 4
                ctx.beginPath()
                ctx.arc(cx, cy, esterno, inizio, fine)
                ctx.arc(cx, cy, interno, fine, inizio, true)
                ctx.closePath()
                ctx.globalAlpha = torta.selezionato < 0 || evidenziata ? 1.0 : 0.35
                ctx.fillStyle = fetta.colore.length > 0 ? fetta.colore : Stile.testoSecondario
                ctx.fill()
                inizio = fine
            }
            ctx.globalAlpha = 1.0
        }
    }

    // Testi al centro: totale, oppure la fetta evidenziata.
    Column {
        anchors.centerIn: parent
        width: (torta.raggio - torta.spessore) * 1.6
        spacing: 2

        readonly property var fetta: torta.fettaSelezionata()

        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: parent.fetta ? parent.fetta.nome : torta.titoloCentro
            color: Stile.testoSecondario
            font.pixelSize: 13
            elide: Text.ElideRight
        }
        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: parent.fetta ? parent.fetta.importo : torta.valoreCentro
            font.pixelSize: 20
            font.bold: true
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 12
        }
        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            visible: parent.fetta !== null
            text: parent.fetta ? parent.fetta.percentuale : ""
            color: Stile.testoSecondario
            font.pixelSize: 13
        }
    }

    // Tocco su una fetta: la evidenzia (un secondo tocco la deseleziona).
    TapHandler {
        onTapped: (punto) => {
            const dx = punto.position.x - torta.width / 2
            const dy = punto.position.y - torta.height / 2
            const distanza = Math.sqrt(dx * dx + dy * dy)
            if (distanza > torta.raggio || distanza < torta.raggio - torta.spessore) {
                torta.sceltaFetta(-1)
                return
            }
            // Angolo da ore 12 in senso orario, tra 0 e 1 giro.
            let angolo = Math.atan2(dy, dx) + Math.PI / 2
            if (angolo < 0)
                angolo += 2 * Math.PI
            const giro = angolo / (2 * Math.PI)
            let cumulata = 0
            for (let i = 0; i < torta.fette.length; ++i) {
                cumulata += torta.fette[i].frazione
                if (giro <= cumulata) {
                    const gruppo = torta.fette[i].gruppo
                    torta.sceltaFetta(gruppo === torta.selezionato ? -1 : gruppo)
                    return
                }
            }
        }
    }
}
