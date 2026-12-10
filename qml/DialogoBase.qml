import QtQuick
import QtQuick.Controls

// Dialogo modale al centro della finestra, largo al massimo larghezzaMassima.
// Le larghezze si calcolano dalla finestra e non dal dialogo: availableWidth
// dipende dal contenuto e creerebbe un ciclo di binding.
Dialog {
    property real larghezzaMassima: 420
    // Spazio lasciato libero in tutto ai lati della finestra.
    property real spazioLaterale: 32
    readonly property real larghezzaEsterna: Math.min(larghezzaMassima,
        (Overlay.overlay ? Overlay.overlay.width : larghezzaMassima) - spazioLaterale)
    // Larghezza da dare al contenuto: quella del dialogo meno i margini dello stile.
    readonly property real larghezzaContenuto: larghezzaEsterna - 48

    modal: true
    anchors.centerIn: Overlay.overlay
    width: larghezzaEsterna
}
