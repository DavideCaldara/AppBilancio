pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Guscio dell'app: barra inferiore su telefono, barra laterale su desktop.
ApplicationWindow {
    id: finestra

    required property StatoViewModel stato
    required property HomeViewModel home
    required property ModuloMovimentoViewModel modulo
    required property RiepilogoViewModel riepilogo
    required property RiconciliazioneViewModel riconciliazione
    required property StatisticheViewModel statistiche
    required property RicorrentiViewModel ricorrenti
    required property RegolaViewModel regola
    required property InvestimentiViewModel investimenti
    required property StrumentoViewModel strumento
    required property PreferenzeViewModel preferenze
    required property CategorieViewModel categorie
    required property NovitaViewModel novita
    required property BenzinaViewModel benzina
    required property SalvadanaiViewModel salvadanai
    required property SalvadanaioViewModel salvadanaio

    // Dopo un aggiornamento si aprono le novità della versione.
    Component.onCompleted: if (novita.daMostrare) pila.push(paginaNovita, { allAvvio: true })

    readonly property bool largo: width >= Stile.larghezzaDesktop
    property bool tempoMinimoCaricamentoTrascorso: false
    readonly property bool interfacciaPronta: tempoMinimoCaricamentoTrascorso && caricatoreGuscio.status === Loader.Ready
    property int sezione: 0

    // Sezioni visitate prima di quella attuale, dalla più vecchia: il tasto
    // «indietro» di Android le ripercorre fino ai Movimenti, che sono la radice
    // (tornarci azzera la cronologia). Ogni sezione compare una volta sola.
    property var cronologia: []
    property int sezioneMostrata: 0
    property bool tornandoIndietro: false

    onSezioneChanged: {
        if (!tornandoIndietro) {
            if (sezione === 0)
                cronologia = []
            else if (sezione !== sezioneMostrata)
                cronologia = cronologia.filter(s => s !== sezione && s !== sezioneMostrata).concat([sezioneMostrata])
        }
        sezioneMostrata = sezione
    }

    // Vero se il tasto «indietro» ha una sezione a cui tornare.
    function tornaAllaSezionePrecedente() {
        if (sezione === 0)
            return false
        const precedenti = cronologia.slice()
        const precedente = precedenti.length > 0 ? precedenti.pop() : 0
        cronologia = precedenti
        tornandoIndietro = true
        sezione = precedente
        tornandoIndietro = false
        return true
    }
    readonly property var sezioni: [
        qsTr("Movimenti"), qsTr("Statistiche"), qsTr("Ricorrenti"), qsTr("Investimenti"), qsTr("Impostazioni")
    ]
    // Icone delle sezioni, nello stesso ordine (vedi Icona.qml).
    readonly property var iconeSezioni: ["movimenti", "statistiche", "ricorrenti", "investimenti", "impostazioni"]

    width: 1024
    height: 720
    minimumWidth: 320
    minimumHeight: 480
    visible: true
    title: qsTr("Bilancio")

    color: Stile.sfondo
    // Chiaro o scuro secondo la preferenza (o il dispositivo): Stile.scuro lo segue.
    Material.theme: Stile.scuro ? Material.Dark : Material.Light
    Material.primary: Stile.accento
    Material.accent: Stile.accento
    Material.background: Stile.sfondo

    // Contenitore di una sezione con dissolvenza (vedi il guscio).
    // Con un tocco la sezione nuova sale in dissolvenza; con lo scorrimento
    // orizzontale entra di lato, dalla parte da cui arriva.
    component SezioneAnimata: Item {
        id: sezioneAnimata
        required property int indice
        readonly property bool attiva: finestra.sezione === indice

        anchors.fill: parent
        opacity: attiva ? 1 : 0
        visible: opacity > 0
        Behavior on opacity { NumberAnimation { duration: 200; easing.type: Easing.OutCubic } }
        transform: Translate {
            x: sezioneAnimata.attiva ? finestra.trascinamento
               : (finestra.versoCambio === 0 ? 0
                  : (sezioneAnimata.indice > finestra.sezione ? 1 : -1) * sezioneAnimata.width * 0.3)
            y: sezioneAnimata.attiva || finestra.versoCambio !== 0 ? 0 : 16
            Behavior on x {
                enabled: !finestra.trascinando && !finestra.posizionamentoIstantaneo
                NumberAnimation { duration: 240; easing.type: Easing.OutCubic }
            }
            Behavior on y {
                enabled: !finestra.posizionamentoIstantaneo
                NumberAnimation { duration: 220; easing.type: Easing.OutCubic }
            }
        }
    }

    // --- Scorrimento orizzontale tra le sezioni (solo telefono) ----------------
    // Durante il trascinamento la sezione segue il dito con un po' di resistenza;
    // al rilascio, oltre una certa distanza o con uno scatto, si passa alla
    // sezione accanto, altrimenti si torna al posto.
    property real trascinamento: 0
    property bool trascinando: false
    property int versoCambio: 0               // +1 avanti, -1 indietro, 0 = cambio con un tocco
    property bool posizionamentoIstantaneo: false

    function concludiScorrimento(spostamento, velocita, larghezza) {
        const verso = (spostamento < -larghezza * 0.2 || (velocita < -600 && spostamento < -30)) ? 1
                    : (spostamento > larghezza * 0.2 || (velocita > 600 && spostamento > 30)) ? -1 : 0
        const nuova = sezione + verso
        if (verso !== 0 && nuova >= 0 && nuova < sezioni.length) {
            // La sezione che arriva si mette subito di lato, poi entra animata.
            posizionamentoIstantaneo = true
            versoCambio = verso
            posizionamentoIstantaneo = false
            trascinando = false
            sezione = nuova
            trascinamento = 0
            fineCambio.restart()
        } else {
            trascinando = false
            trascinamento = 0
        }
    }

    Timer {
        id: fineCambio
        interval: 320
        onTriggered: finestra.versoCambio = 0
    }

    Timer {
        interval: 900
        running: true
        onTriggered: finestra.tempoMinimoCaricamentoTrascorso = true
    }

    StackView {
        id: pila
        anchors.fill: parent
        initialItem: caricatoreGuscio

        // Una pagina aperta sopra (movimento, regola, strumento…) entra da destra
        // in dissolvenza ed esce dalla stessa parte; sotto, il guscio sfuma.
        pushEnter: Transition {
            ParallelAnimation {
                NumberAnimation { property: "x"; from: pila.width * 0.25; to: 0; duration: 260; easing.type: Easing.OutCubic }
                NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 200; easing.type: Easing.OutCubic }
            }
        }
        pushExit: Transition {
            NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 260; easing.type: Easing.OutCubic }
        }
        popEnter: Transition {
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 220; easing.type: Easing.OutCubic }
        }
        popExit: Transition {
            ParallelAnimation {
                NumberAnimation { property: "x"; from: 0; to: pila.width * 0.25; duration: 220; easing.type: Easing.InCubic }
                NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 220; easing.type: Easing.InCubic }
            }
        }
    }

    Loader {
        id: caricatoreGuscio
        asynchronous: true
        sourceComponent: guscio
    }

    Component {
        id: guscio

        RowLayout {
            spacing: 0

            // Barra laterale (desktop)
            Pane {
                visible: finestra.largo
                Layout.fillHeight: true
                Layout.preferredWidth: 240
                padding: 12
                Material.background: Stile.superficie

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 4

                    Label {
                        Layout.margins: 12
                        Layout.bottomMargin: 16
                        text: qsTr("Bilancio")
                        font.pixelSize: 22
                        font.bold: true
                    }

                    // Sezione attiva: capsula d'accento tenue.
                    Repeater {
                        model: finestra.sezioni
                        delegate: ItemDelegate {
                            id: voceLaterale
                            required property int index
                            required property string modelData
                            readonly property bool attiva: finestra.sezione === index
                            Layout.fillWidth: true
                            implicitHeight: 52
                            leftPadding: 18
                            text: modelData
                            onClicked: finestra.sezione = index

                            background: Rectangle {
                                radius: height / 2
                                color: voceLaterale.attiva ? Stile.accentoTenue
                                     : (voceLaterale.hovered ? Stile.tenue : "transparent")
                                Behavior on color { ColorAnimation { duration: 160 } }
                            }
                            contentItem: RowLayout {
                                spacing: 14
                                Icona {
                                    nome: finestra.iconeSezioni[voceLaterale.index]
                                    colore: voceLaterale.attiva ? Stile.accento : Stile.testoSecondario
                                }
                                Label {
                                    Layout.fillWidth: true
                                    text: voceLaterale.modelData
                                    font.pixelSize: 15
                                    font.bold: voceLaterale.attiva
                                    color: voceLaterale.attiva ? Stile.accento : Material.foreground
                                }
                            }
                        }
                    }

                    Item { Layout.fillHeight: true }
                }
            }

            // Sezioni: quella scelta entra con una dissolvenza (salendo di poco, o di
            // lato se si è scorso), quella lasciata sfuma; a dissolvenza finita è invisibile.
            Item {
                id: contenitoreSezioni
                Layout.fillWidth: true
                Layout.fillHeight: true

                // Solo orizzontale: lo scorrimento verticale resta alle liste.
                DragHandler {
                    id: gestoSezioni
                    enabled: !finestra.largo
                    target: null
                    xAxis.enabled: true
                    yAxis.enabled: false
                    property real ultimoSpostamento: 0
                    property real ultimaVelocita: 0
                    onTranslationChanged: {
                        if (!active)
                            return
                        ultimoSpostamento = translation.x
                        // Più resistenza dove non c'è una sezione accanto.
                        const bordo = (translation.x > 0 && finestra.sezione === 0)
                                   || (translation.x < 0 && finestra.sezione === finestra.sezioni.length - 1)
                        finestra.trascinamento = translation.x * (bordo ? 0.15 : 0.4)
                    }
                    onCentroidChanged: if (active) ultimaVelocita = centroid.velocity.x
                    onActiveChanged: {
                        if (active) {
                            ultimoSpostamento = 0
                            ultimaVelocita = 0
                            finestra.trascinando = true
                        } else {
                            finestra.concludiScorrimento(ultimoSpostamento, ultimaVelocita, contenitoreSezioni.width)
                        }
                    }
                }

                SezioneAnimata {
                    indice: 0
                    PaginaMovimenti {
                        anchors.fill: parent
                        home: finestra.home
                        ricorrenti: finestra.ricorrenti
                        stato: finestra.stato
                        largo: finestra.largo
                        onApriRicorrenti: finestra.sezione = 2
                        onApriBackup: {
                            finestra.sezione = 4
                            impostazioni.mostraBackup()
                        }
                        onNuovoMovimento: {
                            finestra.modulo.nuovo()
                            pila.push(paginaModulo)
                        }
                        onApriRiepilogo: {
                            finestra.riepilogo.mostraMese(finestra.home.meseIso)
                            pila.push(paginaRiepilogo)
                        }
                        onApriMovimento: (idMovimento) => {
                            if (finestra.modulo.carica(idMovimento))
                                pila.push(paginaModulo)
                        }
                    }
                }
                SezioneAnimata {
                    indice: 1
                    PaginaStatistiche {
                        anchors.fill: parent
                        statistiche: finestra.statistiche
                        largo: finestra.largo
                        onApriBenzina: pila.push(paginaBenzina)
                    }
                }
                SezioneAnimata {
                    indice: 2
                    PaginaRicorrenti {
                        anchors.fill: parent
                        ricorrenti: finestra.ricorrenti
                        largo: finestra.largo
                        onNuovaRegola: {
                            finestra.regola.nuova()
                            pila.push(paginaRegola)
                        }
                        onApriRegola: (idRegola) => {
                            if (finestra.regola.carica(idRegola))
                                pila.push(paginaRegola)
                        }
                    }
                }
                SezioneAnimata {
                    indice: 3
                    PaginaInvestimenti {
                        anchors.fill: parent
                        investimenti: finestra.investimenti
                        salvadanai: finestra.salvadanai
                        largo: finestra.largo
                        onNuovoSalvadanaio: {
                            finestra.salvadanaio.nuovo()
                            pila.push(paginaSalvadanaio)
                        }
                        onApriSalvadanaio: (idSalvadanaio) => {
                            if (finestra.salvadanaio.carica(idSalvadanaio))
                                pila.push(paginaSalvadanaio)
                        }
                        onNuovoStrumento: {
                            finestra.strumento.nuovo()
                            pila.push(paginaStrumento)
                        }
                        onApriStrumento: (idStrumento) => {
                            if (finestra.strumento.carica(idStrumento))
                                pila.push(paginaStrumento)
                        }
                    }
                }
                SezioneAnimata {
                    indice: 4
                    PaginaImpostazioni {
                        id: impostazioni
                        anchors.fill: parent
                        stato: finestra.stato
                        preferenze: finestra.preferenze
                        novita: finestra.novita
                        onApriRiconciliazione: {
                            finestra.riconciliazione.nuova()
                            pila.push(paginaRiconciliazione)
                        }
                        onApriCategorie: pila.push(paginaCategorie)
                        onApriNovita: pila.push(paginaNovita)
                    }
                }
            }
        }
    }

    Component {
        id: paginaModulo

        PaginaModulo {
            modulo: finestra.modulo
            largo: finestra.largo
            onChiudi: pila.pop()
            onEliminaMovimento: (idMovimento) => {
                pila.pop()
                finestra.home.elimina(idMovimento)
            }
            onRendiRicorrente: (idMovimento) => {
                pila.pop()
                if (finestra.regola.nuovaDaMovimento(idMovimento))
                    pila.push(paginaRegola)
            }
        }
    }

    Component {
        id: paginaStrumento

        PaginaStrumento {
            strumento: finestra.strumento
            largo: finestra.largo
            onChiudi: {
                pila.pop()
                finestra.investimenti.aggiorna()
            }
        }
    }

    Component {
        id: paginaRegola

        PaginaRegola {
            regola: finestra.regola
            largo: finestra.largo
            onChiudi: pila.pop()
        }
    }

    Component {
        id: paginaRiconciliazione

        PaginaRiconciliazione {
            riconciliazione: finestra.riconciliazione
            largo: finestra.largo
            onChiudi: pila.pop()
        }
    }

    Component {
        id: paginaSalvadanaio

        PaginaSalvadanaio {
            salvadanaio: finestra.salvadanaio
            largo: finestra.largo
            onChiudi: {
                pila.pop()
                finestra.salvadanai.aggiorna()
            }
        }
    }

    Component {
        id: paginaBenzina

        PaginaBenzina {
            benzina: finestra.benzina
            largo: finestra.largo
            onChiudi: pila.pop()
        }
    }

    Component {
        id: paginaNovita

        PaginaNovita {
            novita: finestra.novita
            largo: finestra.largo
            onChiudi: pila.pop()
        }
    }

    Component {
        id: paginaCategorie

        PaginaCategorie {
            categorie: finestra.categorie
            largo: finestra.largo
            onChiudi: pila.pop()
        }
    }

    Component {
        id: paginaRiepilogo

        PaginaRiepilogo {
            riepilogo: finestra.riepilogo
            largo: finestra.largo
            onChiudi: pila.pop()
        }
    }

    // Dopo ogni salvataggio la home mostra il mese del movimento salvato.
    Connections {
        target: finestra.modulo
        function onSalvato(dataIso) { finestra.home.mostraMeseDi(dataIso) }
    }

    // Vero se il focus attivo è dentro un popup o dialogo aperto nell'overlay,
    // così il tasto «indietro» chiude prima quello invece di cambiare pagina.
    readonly property bool popupConFocusAperto: {
        let item = activeFocusItem
        const overlay = Overlay.overlay
        while (item && overlay) {
            if (item === overlay)
                return true
            item = item.parent
        }
        return false
    }

    // Tasto «indietro» di Android (in Qt 6.12 usa Shortcut "Back", non onClosing):
    // chiude la schermata aperta sopra le sezioni, poi torna alle sezioni
    // visitate prima; quando non resta niente a cui tornare lascia che Android
    // mandi l'app in background. Sul desktop la X della finestra chiude e basta.
    Shortcut {
        sequences: ["Back"]
        enabled: Qt.platform.os === "android"
              && finestra.interfacciaPronta
              && !finestra.popupConFocusAperto
              && (pila.depth > 1 || finestra.sezione !== 0)
        onActivated: {
            if (pila.depth > 1)
                pila.pop()
            else
                finestra.tornaAllaSezionePrecedente()
        }
    }

    // Barra inferiore (telefono), nascosta quando è aperta una schermata sopra il guscio.
    // Se è più larga dello schermo, la barra scorre liberamente. La lista interna
    // sostituisce quella dello stile Material, che si aggancia ai pulsanti e tiene la
    // sezione attiva a 48 px dai bordi: tornando tutta a sinistra rimbalzava e
    // «Movimenti» restava tagliato.
    footer: TabBar {
        id: barraInferiore

        visible: !finestra.largo && pila.depth === 1
        enabled: finestra.interfacciaPronta
        currentIndex: finestra.sezione
        onCurrentIndexChanged: finestra.sezione = currentIndex

        background: Rectangle { color: Stile.superficie }

        contentItem: ListView {
            model: barraInferiore.contentModel
            currentIndex: barraInferiore.currentIndex
            spacing: barraInferiore.spacing
            orientation: ListView.Horizontal
            boundsBehavior: Flickable.StopAtBounds
            flickableDirection: Flickable.AutoFlickIfNeeded
            snapMode: ListView.NoSnap
            highlightRangeMode: ListView.NoHighlightRange
            // Una sezione scelta mezza nascosta entra tutta in vista.
            onCurrentIndexChanged: positionViewAtIndex(currentIndex, ListView.Contain)
        }

        // Icona sopra il nome; la sezione attiva ha l'icona in una capsula d'accento.
        // Le sezioni si dividono la larghezza; se non ci stanno, la barra scorre.
        Repeater {
            model: finestra.sezioni
            delegate: TabButton {
                id: voce
                required property int index
                required property string modelData
                readonly property bool attiva: barraInferiore.currentIndex === index
                // Larghezza dalla finestra, non dalla barra: quella dipende dai pulsanti.
                width: Math.max(implicitWidth, finestra.width / finestra.sezioni.length)
                implicitHeight: 68
                leftPadding: 6
                rightPadding: 6
                text: modelData

                background: Item { }
                contentItem: Column {
                    spacing: 4
                    // La capsula della sezione attiva si allarga e si colora.
                    Item {
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: 56
                        height: 30
                        Rectangle {
                            anchors.centerIn: parent
                            width: voce.attiva ? 56 : 28
                            height: 30
                            radius: 15
                            color: voce.attiva ? Stile.accentoTenue : Qt.alpha(Stile.accentoTenue, 0)
                            Behavior on width { NumberAnimation { duration: 220; easing.type: Easing.OutCubic } }
                            Behavior on color { ColorAnimation { duration: 180 } }
                        }
                        Icona {
                            anchors.centerIn: parent
                            nome: finestra.iconeSezioni[voce.index]
                            colore: voce.attiva ? Stile.accento : Stile.testoSecondario
                            Behavior on colore { ColorAnimation { duration: 180 } }
                        }
                    }
                    Label {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: voce.modelData
                        font.pixelSize: 11
                        font.bold: voce.attiva
                        color: voce.attiva ? Stile.accento : Stile.testoSecondario
                        Behavior on color { ColorAnimation { duration: 180 } }
                    }
                }
            }
        }
    }

    SchermataCaricamento {
        parent: Overlay.overlay
        anchors.fill: parent
        z: 100
        attiva: !finestra.interfacciaPronta
    }
}
