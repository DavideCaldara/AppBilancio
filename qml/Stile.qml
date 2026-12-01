pragma Singleton
import QtQuick

// Colori di presentazione comuni, nelle varianti per tema chiaro e scuro.
QtObject {
    readonly property bool scuro: Application.styleHints.colorScheme === Qt.ColorScheme.Dark

    readonly property color uscita: scuro ? "#ef9a9a" : "#c62828"
    readonly property color entrata: scuro ? "#81c784" : "#2e7d32"
    readonly property color trasferimento: scuro ? "#90caf9" : "#1565c0"
    readonly property color testoSecondario: scuro ? "#b7bcc2" : "#5f6368"
    readonly property color superficie: scuro ? "#262a2e" : "#f3f5f4"
    readonly property color separatore: scuro ? "#3a3f44" : "#dde1df"
    readonly property color pericolo: scuro ? "#e57373" : "#d32f2f"
    readonly property color avviso: scuro ? "#ffb74d" : "#b26a00"

    // Larghezza oltre la quale si usa il layout da desktop (sezione 8).
    readonly property int larghezzaDesktop: 900

    function coloreImporto(tipo, segno) {
        if (tipo === "trasferimento")
            return trasferimento
        return segno > 0 ? entrata : uscita
    }
}
