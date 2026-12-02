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

    readonly property bool largo: width >= Stile.larghezzaDesktop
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

    StackView {
        id: pila
        anchors.fill: parent
        initialItem: guscio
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

            StackLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: finestra.sezione

                PaginaMovimenti {
                    home: finestra.home
                    ricorrenti: finestra.ricorrenti
                    largo: finestra.largo
                    onApriRicorrenti: finestra.sezione = 2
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
                PaginaStatistiche {
                    statistiche: finestra.statistiche
                    largo: finestra.largo
                }
                PaginaRicorrenti {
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
                PaginaInvestimenti {
                    investimenti: finestra.investimenti
                    largo: finestra.largo
                    onNuovoStrumento: {
                        finestra.strumento.nuovo()
                        pila.push(paginaStrumento)
                    }
                    onApriStrumento: (idStrumento) => {
                        if (finestra.strumento.carica(idStrumento))
                            pila.push(paginaStrumento)
                    }
                }
                PaginaImpostazioni {
                    stato: finestra.stato
                    preferenze: finestra.preferenze
                    onApriRiconciliazione: {
                        finestra.riconciliazione.nuova()
                        pila.push(paginaRiconciliazione)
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

    // Tasto «indietro» di Android: chiude la schermata aperta sopra le sezioni,
    // poi torna alle sezioni visitate prima; l'app si chiude solo quando non
    // resta niente a cui tornare. Sul desktop la X della finestra chiude e basta.
    onClosing: (evento) => {
        if (Qt.platform.os !== "android")
            return
        if (pila.depth > 1) {
            evento.accepted = false
            pila.pop()
        } else if (tornaAllaSezionePrecedente()) {
            evento.accepted = false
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
                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: 56
                        height: 30
                        radius: 15
                        color: voce.attiva ? Stile.accentoTenue : "transparent"
                        Icona {
                            anchors.centerIn: parent
                            nome: finestra.iconeSezioni[voce.index]
                            colore: voce.attiva ? Stile.accento : Stile.testoSecondario
                        }
                    }
                    Label {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: voce.modelData
                        font.pixelSize: 11
                        font.bold: voce.attiva
                        color: voce.attiva ? Stile.accento : Stile.testoSecondario
                    }
                }
            }
        }
    }
}
