#include "dati/archiviosqlite.h"
#include "dati/orologiosistema.h"
#include "servizi/serviziobenzina.h"
#include "servizi/serviziosalvadanai.h"
#include "servizi/serviziocategorie.h"
#include "servizi/serviziobackup.h"
#include "servizi/servizioesportazionecsv.h"
#include "servizi/serviziodatiesempio.h"
#include "servizi/serviziomovimenti.h"
#include "servizi/servizioprovacalcoli.h"
#include "servizi/serviziinvestimenti.h"
#include "servizi/serviziriconciliazione.h"
#include "servizi/servizioricorrenze.h"
#include "servizi/serviziosaldi.h"
#include "servizi/serviziostato.h"
#include "viewmodel/backupautomaticoviewmodel.h"
#include "viewmodel/benzinaviewmodel.h"
#include "viewmodel/salvadanaioviewmodel.h"
#include "viewmodel/salvadanaiviewmodel.h"
#include "viewmodel/categorieviewmodel.h"
#include "viewmodel/homeviewmodel.h"
#include "viewmodel/novitaviewmodel.h"
#include "viewmodel/modulomovimentoviewmodel.h"
#include "viewmodel/investimentiviewmodel.h"
#include "viewmodel/regolaviewmodel.h"
#include "viewmodel/riconciliazioneviewmodel.h"
#include "viewmodel/ricorrentiviewmodel.h"
#include "viewmodel/riepilogoviewmodel.h"
#include "viewmodel/statisticheviewmodel.h"
#include "viewmodel/preferenze.h"
#include "viewmodel/preferenzeviewmodel.h"
#include "viewmodel/statoviewmodel.h"
#include "viewmodel/strumentoviewmodel.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QLocale>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QTimer>
#include <QtDebug>

#include <cstdio>
#include <memory>
#include <optional>
#include <string>

using namespace bilancio;

namespace {

// Comandi per lo sviluppo da riga di comando; restituiscono il codice di uscita.
int datiEsempioDaRigaDiComando(Archivio *archivio, const Orologio &orologio, const QString &percorso)
{
    if (!archivio) {
        std::fputs("Database non disponibile.\n", stderr);
        return 1;
    }
    ServizioDatiEsempio datiEsempio(*archivio, orologio);
    const ServizioDatiEsempio::Esito esito = datiEsempio.genera();
    const std::string messaggio = esito.errore.empty()
        ? "Creati " + std::to_string(esito.movimenti) + " movimenti di esempio in " + percorso.toStdString() + "\n"
        : esito.errore + "\n";
    std::fwrite(messaggio.data(), 1, messaggio.size(), esito.errore.empty() ? stdout : stderr);
    return esito.errore.empty() ? 0 : 1;
}

int provaCalcoliDaRigaDiComando(ServizioProvaCalcoli &prova)
{
    const std::string resoconto = prova.esegui();
    std::fwrite(resoconto.data(), 1, resoconto.size(), stdout);
    std::fflush(stdout);
    return 0;
}

void nascondiSplashAndroid(const QQmlApplicationEngine &motore)
{
#ifdef Q_OS_ANDROID
    if (const QList<QObject *> oggetti = motore.rootObjects(); !oggetti.isEmpty()) {
        if (auto *finestra = qobject_cast<QQuickWindow *>(oggetti.constFirst())) {
            // Attende il primo fotogramma disegnato da QML per evitare uno schermo vuoto.
            QObject::connect(
                finestra, &QQuickWindow::frameSwapped, finestra,
                [] { QNativeInterface::QAndroidApplication::hideSplashScreen(250); },
                static_cast<Qt::ConnectionType>(Qt::QueuedConnection | Qt::SingleShotConnection));
            return;
        }
    }
    QNativeInterface::QAndroidApplication::hideSplashScreen(250);
#else
    Q_UNUSED(motore)
#endif
}

} // namespace

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("Bilancio"));
    QGuiApplication::setApplicationVersion(QStringLiteral(BILANCIO_VERSIONE));
    QLocale::setDefault(QLocale(QLocale::Italian, QLocale::Italy));
    // Material su tutte le piattaforme; il tema chiaro/scuro lo decidono le preferenze.
    QQuickStyle::setStyle(QStringLiteral("Material"));

    // Composizione: orologio, archivio, servizi, viewmodel. L'ordine delle
    // dichiarazioni garantisce che il motore QML sia distrutto per primo.
    const OrologioDiSistema orologio;

    // Cartella privata dell'app (su Android non è accessibile alle altre app).
    const QString cartellaDati = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(cartellaDati);
    // «--database <file>» (sviluppo): usa un altro file al posto di quello dell'app.
    QString percorsoDatabase = QDir(cartellaDati).filePath(QStringLiteral("bilancio.db"));
    const QStringList argomentiAvvio = QCoreApplication::arguments();
    if (const qsizetype indice = argomentiAvvio.indexOf(QStringLiteral("--database"));
        indice >= 0 && indice + 1 < argomentiAvvio.size())
        percorsoDatabase = argomentiAvvio.at(indice + 1);

    // Azzeramento richiesto dalle impostazioni: database e preferenze ripartono da zero.
    QString erroreAzzeramento;
    if (ArchivioSqlite::applicaAzzeramentoPendente(percorsoDatabase, &erroreAzzeramento)) {
        QFile::remove(preferenze::percorso());
        qInfo() << "Dati e preferenze azzerati all'avvio.";
    } else if (!erroreAzzeramento.isEmpty()) {
        qWarning().noquote() << "Azzeramento non riuscito:" << erroreAzzeramento;
    }

    // Tema dalle preferenze, prima di creare l'interfaccia.
    // «--tema chiaro|scuro» (sviluppo): forza un tema per questa esecuzione, senza salvarlo.
    PreferenzeViewModel preferenzeInterfaccia;
    if (const qsizetype indice = argomentiAvvio.indexOf(QStringLiteral("--tema"));
        indice >= 0 && indice + 1 < argomentiAvvio.size())
        preferenzeInterfaccia.applicaTemporaneamente(argomentiAvvio.at(indice + 1) == QStringLiteral("scuro")
                                                         ? PreferenzeViewModel::Scuro : PreferenzeViewModel::Chiaro);

    QString erroreRipristino;
    if (ArchivioSqlite::applicaRipristinoPendente(percorsoDatabase, &erroreRipristino))
        qInfo() << "Backup ripristinato all'avvio.";
    else if (!erroreRipristino.isEmpty())
        qWarning().noquote() << "Ripristino del backup non riuscito:" << erroreRipristino;

    std::unique_ptr<ArchivioSqlite> archivio;
    QString erroreAvvio;
    try {
        archivio = ArchivioSqlite::apri(percorsoDatabase, orologio);
    } catch (const std::exception &errore) {
        erroreAvvio = QCoreApplication::translate("main", "Impossibile aprire il database: %1")
                          .arg(QString::fromUtf8(errore.what()));
        qCritical().noquote() << erroreAvvio;
    }

    ServizioProvaCalcoli servizioProva([](const Orologio &orologioProva) -> std::unique_ptr<Archivio> {
        return ArchivioSqlite::apri(ArchivioSqlite::inMemoria, orologioProva);
    });

    const QStringList argomenti = QCoreApplication::arguments();
    if (argomenti.contains(QStringLiteral("--dati-esempio")))
        return datiEsempioDaRigaDiComando(archivio.get(), orologio, percorsoDatabase);
    if (argomenti.contains(QStringLiteral("--prova-calcoli")))
        return provaCalcoliDaRigaDiComando(servizioProva);

    if (!archivio) {
        // Senza database l'app non può funzionare: mostra solo l'errore.
        QQmlApplicationEngine motore;
        motore.setInitialProperties({{QStringLiteral("messaggio"), erroreAvvio}});
        motore.loadFromModule("Bilancio", "FinestraErrore");
        nascondiSplashAndroid(motore);
        return QGuiApplication::exec();
    }

    ServizioStato servizioStato(*archivio);
    ServizioBackup servizioBackup(*archivio);
    ServizioEsportazioneCsv servizioEsportazioneCsv(*archivio);
    ServizioMovimenti servizioMovimenti(*archivio, orologio);
    ServizioSaldi servizioSaldi(*archivio);
    ServizioDatiEsempio servizioDatiEsempio(*archivio, orologio);
    ServizioCategorie servizioCategorie(*archivio);
    ServizioRiconciliazione servizioRiconciliazione(*archivio, orologio);
    ServizioRicorrenze servizioRicorrenze(*archivio, orologio);
    ServizioInvestimenti servizioInvestimenti(*archivio, orologio);
    ServizioBenzina servizioBenzina(*archivio, orologio);
    ServizioSalvadanai servizioSalvadanai(*archivio, orologio);

    // Le spese ricorrenti scadute si registrano prima di costruire la home,
    // così la prima schermata mostra già i movimenti generati (sezione 10).
    RicorrentiViewModel ricorrenti(servizioRicorrenze);
    ricorrenti.genera();

    StatoViewModel stato(&servizioStato, &servizioDatiEsempio, &servizioProva, &servizioBackup,
                         &servizioEsportazioneCsv, orologio, erroreAvvio);
    BackupAutomaticoViewModel backupAutomatico(servizioBackup, orologio);
    HomeViewModel home(servizioMovimenti, servizioSaldi, servizioCategorie);
    ModuloMovimentoViewModel modulo(servizioMovimenti, servizioCategorie, servizioBenzina);
    RiepilogoViewModel riepilogo(servizioSaldi, servizioMovimenti);
    RiconciliazioneViewModel riconciliazione(servizioRiconciliazione);
    StatisticheViewModel statistiche(servizioSaldi, servizioMovimenti);
    RegolaViewModel regola(servizioRicorrenze, servizioCategorie, servizioMovimenti);
    InvestimentiViewModel investimenti(servizioInvestimenti);
    StrumentoViewModel strumento(servizioInvestimenti);
    CategorieViewModel gestioneCategorie(servizioCategorie);
    NovitaViewModel novita;
    BenzinaViewModel benzina(servizioBenzina);
    SalvadanaiViewModel salvadanai(servizioSalvadanai);
    SalvadanaioViewModel salvadanaio(servizioSalvadanai, servizioMovimenti);
    QObject::connect(&salvadanaio, &SalvadanaioViewModel::salvadanaiCambiati, &salvadanai, &SalvadanaiViewModel::aggiorna);

    // Una regola salvata può avere arretrati da registrare subito; i movimenti
    // generati aggiornano la home.
    QObject::connect(&regola, &RegolaViewModel::regoleCambiate, &ricorrenti, &RicorrentiViewModel::genera);
    QObject::connect(&ricorrenti, &RicorrentiViewModel::movimentiCambiati, &home, &HomeViewModel::aggiorna);
    // Al ritorno in primo piano si generano le scadenze maturate nel frattempo.
    QObject::connect(&app, &QGuiApplication::applicationStateChanged, &ricorrenti, [&ricorrenti](Qt::ApplicationState stato) {
        if (stato == Qt::ApplicationActive)
            ricorrenti.genera();
    });
    // Il backup automatico si controlla al ritorno in primo piano e all'avvio,
    // dopo aver mostrato la finestra.
    QObject::connect(&app, &QGuiApplication::applicationStateChanged, &backupAutomatico,
                     [&backupAutomatico](Qt::ApplicationState stato) {
        if (stato == Qt::ApplicationActive)
            backupAutomatico.controlla();
    });
    QTimer::singleShot(0, &backupAutomatico, &BackupAutomaticoViewModel::controlla);
    QObject::connect(&stato, &StatoViewModel::movimentiCambiati, &home, &HomeViewModel::tornaAOggi);
    // Categorie rinominate, archiviate o nuove: la home riprende nomi e filtro.
    QObject::connect(&gestioneCategorie, &CategorieViewModel::categorieCambiate, &home, [&home] {
        home.aggiornaOpzioniFiltro();
        home.aggiorna();
    });

    QQmlApplicationEngine motore;
    QObject::connect(
        &motore, &QQmlApplicationEngine::objectCreationFailed,
        &app, []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    motore.setInitialProperties({
        {QStringLiteral("stato"), QVariant::fromValue(&stato)},
        {QStringLiteral("backupAutomatico"), QVariant::fromValue(&backupAutomatico)},
        {QStringLiteral("home"), QVariant::fromValue(&home)},
        {QStringLiteral("modulo"), QVariant::fromValue(&modulo)},
        {QStringLiteral("riepilogo"), QVariant::fromValue(&riepilogo)},
        {QStringLiteral("riconciliazione"), QVariant::fromValue(&riconciliazione)},
        {QStringLiteral("statistiche"), QVariant::fromValue(&statistiche)},
        {QStringLiteral("ricorrenti"), QVariant::fromValue(&ricorrenti)},
        {QStringLiteral("regola"), QVariant::fromValue(&regola)},
        {QStringLiteral("investimenti"), QVariant::fromValue(&investimenti)},
        {QStringLiteral("strumento"), QVariant::fromValue(&strumento)},
        {QStringLiteral("preferenze"), QVariant::fromValue(&preferenzeInterfaccia)},
        {QStringLiteral("categorie"), QVariant::fromValue(&gestioneCategorie)},
        {QStringLiteral("novita"), QVariant::fromValue(&novita)},
        {QStringLiteral("benzina"), QVariant::fromValue(&benzina)},
        {QStringLiteral("salvadanai"), QVariant::fromValue(&salvadanai)},
        {QStringLiteral("salvadanaio"), QVariant::fromValue(&salvadanaio)},
    });
    motore.loadFromModule("Bilancio", "Main");
    nascondiSplashAndroid(motore);

    return QGuiApplication::exec();
}
