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

    readonly property bool largo: width >= Stile.larghezzaDesktop
    property int sezione: 0
    readonly property var sezioni: [
        qsTr("Movimenti"), qsTr("Statistiche"), qsTr("Ricorrenti"), qsTr("Investimenti"), qsTr("Impostazioni")
    ]

    width: 1024
    height: 720
    minimumWidth: 320
    minimumHeight: 480
    visible: true
    title: qsTr("Bilancio")

    Material.theme: Material.System
    Material.primary: Material.Teal
    Material.accent: Material.Teal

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
                Layout.preferredWidth: 220
                padding: 0
                Material.background: Stile.superficie

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 2

                    Label {
                        Layout.margins: 20
                        text: qsTr("Bilancio")
                        font.pixelSize: 22
                        font.bold: true
                    }

                    Repeater {
                        model: finestra.sezioni
                        delegate: ItemDelegate {
                            required property int index
                            required property string modelData
                            Layout.fillWidth: true
                            text: modelData
                            highlighted: finestra.sezione === index
                            onClicked: finestra.sezione = index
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

    // Tasto «indietro» di Android: chiude il modulo invece dell'app.
    onClosing: (evento) => {
        if (pila.depth > 1) {
            evento.accepted = false
            pila.pop()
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

        contentItem: ListView {
            model: barraInferiore.contentModel
            currentIndex: barraInferiore.currentIndex
            spacing: barraInferiore.spacing
            orientation: ListView.Horizontal
            boundsBehavior: Flickable.StopAtBounds
            flickableDirection: Flickable.AutoFlickIfNeeded
            snapMode: ListView.NoSnap
            highlightRangeMode: ListView.NoHighlightRange
            highlightMoveDuration: 250
            highlightResizeDuration: 0
            highlightFollowsCurrentItem: true
            highlight: Item {
                z: 2
                Rectangle {
                    width: parent.width
                    height: 2
                    color: barraInferiore.Material.accentColor
                }
            }
            // Una sezione scelta mezza nascosta entra tutta in vista.
            onCurrentIndexChanged: positionViewAtIndex(currentIndex, ListView.Contain)
        }

        Repeater {
            model: finestra.sezioni
            delegate: TabButton {
                required property string modelData
                text: modelData
                font.pixelSize: 12
                width: implicitWidth
            }
        }
    }
}
