pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

// Campo di testo dello stile dell'app: riquadro tenue arrotondato, etichetta
// che sale all'interno, bordo d'accento quando ha il fuoco.
TextField {
    id: campo

    // Segnaposto fisso al posto dell'etichetta che sale (per gli importi):
    // resta allineato al testo e sparisce appena si scrive.
    property string segnaposto

    // Campo per importi: il viewmodel tiene il testo grezzo (cifre e virgola,
    // senza punti) in `valoreImporto`; il campo lo mostra con il punto delle
    // migliaia (1.900,50) e a ogni modifica emette `importoModificato` con il
    // testo grezzo. Il punto digitato dalla tastiera vale come virgola.
    property bool importo: false
    property string valoreImporto
    signal importoModificato(string valore)

    // «1900,5» -> «1.900,5». Un testo non numerico resta com'è.
    function raggruppa(grezzo: string): string {
        const negativo = grezzo.startsWith("-")
        const corpo = negativo ? grezzo.slice(1) : grezzo
        const virgola = corpo.indexOf(",")
        const intera = virgola >= 0 ? corpo.slice(0, virgola) : corpo
        const resto = virgola >= 0 ? corpo.slice(virgola) : ""
        if (!/^\d*$/.test(intera))
            return grezzo
        return (negativo ? "-" : "") + intera.replace(/\B(?=(\d{3})+(?!\d))/g, ".") + resto
    }

    Binding on text {
        when: campo.importo
        value: campo.raggruppa(campo.valoreImporto)
        restoreMode: Binding.RestoreNone
    }

    onTextEdited: {
        if (!importo)
            return
        let scritto = text
        let posizione = cursorPosition
        // Un punto appena digitato è il separatore dei decimali.
        const precedente = raggruppa(valoreImporto)
        if (scritto.length === precedente.length + 1 && posizione > 0 && scritto.charAt(posizione - 1) === ".") {
            const altraVirgola = scritto.indexOf(",") >= 0
            scritto = scritto.slice(0, posizione - 1) + (altraVirgola ? "" : ",") + scritto.slice(posizione)
            if (altraVirgola)
                posizione -= 1
        }
        // Cifre (e virgola) a sinistra del cursore, per rimetterlo nello stesso punto.
        let significativi = 0
        for (let i = 0; i < posizione && i < scritto.length; ++i) {
            if (scritto.charAt(i) !== ".")
                ++significativi
        }
        const grezzo = scritto.replace(/\./g, "")
        const mostrato = raggruppa(grezzo)
        text = mostrato
        let nuova = 0
        for (let contate = 0; nuova < mostrato.length && contate < significativi; ++nuova) {
            if (mostrato.charAt(nuova) !== ".")
                ++contate
        }
        cursorPosition = nuova
        importoModificato(grezzo)
    }

    Material.containerStyle: segnaposto.length > 0 ? Material.Outlined : Material.Filled

    background: Rectangle {
        implicitHeight: 56
        radius: Stile.raggioCampo
        color: Stile.tenue
        // Un campo in sola lettura (importo composto col tastierino) non mostra il fuoco.
        border.width: campo.activeFocus && !campo.readOnly ? 2 : 0
        border.color: Stile.accento
        opacity: campo.enabled ? 1 : 0.5
    }

    Label {
        anchors.fill: parent
        anchors.leftMargin: campo.leftPadding
        anchors.rightMargin: campo.rightPadding
        visible: campo.segnaposto.length > 0 && campo.text.length === 0
        text: campo.segnaposto
        font: campo.font
        horizontalAlignment: campo.horizontalAlignment
        verticalAlignment: Text.AlignVCenter
        color: Stile.testoSecondario
        opacity: 0.6
    }
}
