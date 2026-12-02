pragma Singleton
pragma ComponentBehavior: Bound
import QtQuick

// Colori e forme di presentazione comuni, nelle varianti per tema chiaro e scuro.
// Stile «morbido»: pagine su uno sfondo tenue, riquadri bianchi molto arrotondati,
// senza ombre; il verde è l'unico colore d'accento.
QtObject {
    readonly property bool scuro: Application.styleHints.colorScheme === Qt.ColorScheme.Dark

    readonly property color uscita: scuro ? "#f19a9a" : "#c62828"
    readonly property color entrata: scuro ? "#7fd48e" : "#2e7d32"
    readonly property color trasferimento: scuro ? "#90caf9" : "#1565c0"
    readonly property color testoSecondario: scuro ? "#a3aaa8" : "#5f6664"
    readonly property color pericolo: scuro ? "#e57373" : "#d32f2f"
    readonly property color avviso: scuro ? "#ffb74d" : "#b26a00"

    // Superfici: sfondo della pagina, riquadri sopra lo sfondo, campi e capsule.
    readonly property color sfondo: scuro ? "#141719" : "#f6f8f7"
    readonly property color superficie: scuro ? "#1f2427" : "#ffffff"
    readonly property color tenue: scuro ? "#2a3034" : "#edf1ef"
    readonly property color separatore: scuro ? "#323a3e" : "#e1e7e4"

    // Accento: pulsanti principali, sezione attiva, campo con il fuoco.
    readonly property color accento: scuro ? "#5fd4b0" : "#0f7b63"
    readonly property color accentoTenue: scuro ? "#17382f" : "#d5f1e7"

    // Raggi degli angoli.
    readonly property int raggioRiquadro: 24
    readonly property int raggioCampo: 16
    readonly property int raggioPiccolo: 12

    // Larghezza oltre la quale si usa il layout da desktop (sezione 8).
    readonly property int larghezzaDesktop: 900

    function coloreImporto(tipo, segno) {
        if (tipo === "trasferimento")
            return trasferimento
        return segno > 0 ? entrata : uscita
    }

    // Colore di un'icona o di un'iniziale: nel tema scuro una tinta più chiara.
    function tinta(colore) {
        return scuro ? Qt.lighter(colore, 1.55) : colore
    }

    // Colore tenue di sfondo per un'icona del colore indicato.
    function velato(colore) {
        return Qt.alpha(colore, scuro ? 0.28 : 0.15)
    }
}
