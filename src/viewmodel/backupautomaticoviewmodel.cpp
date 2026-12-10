#include "viewmodel/backupautomaticoviewmodel.h"

#include "dominio/orologio.h"
#include "servizi/serviziobackup.h"
#include "viewmodel/formato.h"
#include "viewmodel/preferenze.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QSettings>
#include <QStandardPaths>

#ifdef Q_OS_ANDROID
#include <QJniObject>
#include <QtCore/qcoreapplication_platform.h>
#endif

#include <exception>
#include <optional>

namespace bilancio {

namespace {

const QString chiaveCartella = QStringLiteral("backupAutomatico/cartella");
const QString chiaveNomeCartella = QStringLiteral("backupAutomatico/nomeCartella");
const QString chiaveUltima = QStringLiteral("backupAutomatico/ultima"); // data ISO

#ifdef Q_OS_ANDROID
constexpr const char *classeJava = "it/personale/bilancio/CartellaBackup";

std::optional<QString> chiamaTesto(const char *metodo, const QString &cartella)
{
    const auto context = QNativeInterface::QAndroidApplication::context();
    const QJniObject cartellaJni = QJniObject::fromString(cartella);
    const QJniObject risultato = QJniObject::callStaticObjectMethod(
        classeJava, metodo, "(Landroid/content/Context;Ljava/lang/String;)Ljava/lang/String;",
        context.object<jobject>(), cartellaJni.object<jstring>());
    if (!risultato.isValid())
        return std::nullopt;
    return risultato.toString();
}

std::optional<QString> conservaAccesso(const QString &cartella)
{
    return chiamaTesto("conserva", cartella);
}

QString nomeDellaCartella(const QString &cartella)
{
    return chiamaTesto("nome", cartella).value_or(QString());
}

void rilasciaAccesso(const QString &cartella)
{
    const auto context = QNativeInterface::QAndroidApplication::context();
    const QJniObject cartellaJni = QJniObject::fromString(cartella);
    QJniObject::callStaticMethod<void>(classeJava, "rilascia", "(Landroid/content/Context;Ljava/lang/String;)V",
                                       context.object<jobject>(), cartellaJni.object<jstring>());
}

bool salvaNellaCartella(const QString &cartella, const QString &percorso, const QString &nome, int copie)
{
    const auto context = QNativeInterface::QAndroidApplication::context();
    const QJniObject cartellaJni = QJniObject::fromString(cartella);
    const QJniObject percorsoJni = QJniObject::fromString(percorso);
    const QJniObject nomeJni = QJniObject::fromString(nome);
    return QJniObject::callStaticMethod<jboolean>(
               classeJava, "salva",
               "(Landroid/content/Context;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;I)Z",
               context.object<jobject>(), cartellaJni.object<jstring>(), percorsoJni.object<jstring>(),
               nomeJni.object<jstring>(), static_cast<jint>(copie)) == JNI_TRUE;
}
#else
// Sul PC il backup automatico non c'è: disponibile() è falso.
std::optional<QString> conservaAccesso(const QString &) { return std::nullopt; }
QString nomeDellaCartella(const QString &) { return {}; }
void rilasciaAccesso(const QString &) {}
bool salvaNellaCartella(const QString &, const QString &, const QString &, int) { return false; }
#endif

} // namespace

BackupAutomaticoViewModel::BackupAutomaticoViewModel(ServizioBackup &servizio, const Orologio &orologio,
                                                     QObject *parent)
    : QObject(parent)
    , m_servizio(servizio)
    , m_orologio(orologio)
{
    if (!disponibile())
        return;
    const QSettings impostazioni = preferenze::apri();
    m_cartella = impostazioni.value(chiaveCartella).toString();
    m_nomeCartella = impostazioni.value(chiaveNomeCartella).toString();
    m_ultima = QDate::fromString(impostazioni.value(chiaveUltima).toString(), Qt::ISODate);
}

bool BackupAutomaticoViewModel::disponibile() const
{
#ifdef Q_OS_ANDROID
    return true;
#else
    return false;
#endif
}

QDate BackupAutomaticoViewModel::dataOggi() const
{
    return formato::data(m_orologio.oggi());
}

QString BackupAutomaticoViewModel::ultimaCopia() const
{
    if (!m_ultima.isValid())
        return tr("Nessuna copia automatica fatta finora.");
    const qint64 giorni = m_ultima.daysTo(dataOggi());
    if (giorni <= 0)
        return tr("Ultima copia automatica: oggi.");
    if (giorni == 1)
        return tr("Ultima copia automatica: ieri.");
    return tr("Ultima copia automatica: %1 giorni fa.").arg(giorni);
}

void BackupAutomaticoViewModel::scegliCartella(const QUrl &cartella)
{
    if (!disponibile())
        return;
    const std::optional<QString> indirizzo = conservaAccesso(QString::fromLatin1(cartella.toEncoded()));
    if (!indirizzo) {
        m_errore = tr("Android non ha dato accesso a questa cartella: scegline un'altra.");
        emit cambiato();
        return;
    }
    if (attivo() && m_cartella != *indirizzo)
        rilasciaAccesso(m_cartella);

    m_cartella = *indirizzo;
    m_nomeCartella = nomeDellaCartella(m_cartella);
    m_ultima = QDate(); // nella cartella nuova non c'è ancora nessuna copia
    QSettings impostazioni = preferenze::apri();
    impostazioni.setValue(chiaveCartella, m_cartella);
    impostazioni.setValue(chiaveNomeCartella, m_nomeCartella);
    impostazioni.remove(chiaveUltima);
    impostazioni.sync();
    copiaOra();
}

void BackupAutomaticoViewModel::disattiva()
{
    if (attivo())
        rilasciaAccesso(m_cartella);
    QSettings impostazioni = preferenze::apri();
    impostazioni.remove(QStringLiteral("backupAutomatico"));
    impostazioni.sync();
    m_cartella.clear();
    m_nomeCartella.clear();
    m_ultima = QDate();
    m_errore.clear();
    emit cambiato();
}

void BackupAutomaticoViewModel::copiaOra()
{
    if (!attivo())
        return;

    // La copia si prepara nella cartella privata dell'app e poi si porta in quella scelta.
    const QString percorso = QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
                                 .filePath(QStringLiteral("backup-automatico.tmp"));
    const QString nome = QStringLiteral("bilancio-automatico-")
                         + QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss"))
                         + QStringLiteral(".db");
    bool riuscita = false;
    try {
        m_servizio.creaBackup(percorso.toUtf8().toStdString());
        riuscita = salvaNellaCartella(m_cartella, percorso, nome, copieConservate);
    } catch (const std::exception &) {
        // resta non riuscita
    }
    QFile::remove(percorso);

    if (riuscita) {
        m_ultima = dataOggi();
        m_errore.clear();
        QSettings impostazioni = preferenze::apri();
        impostazioni.setValue(chiaveUltima, m_ultima.toString(Qt::ISODate));
        impostazioni.sync();
    } else {
        m_errore = tr("Il backup automatico non è riuscito: controlla la cartella o scegline un'altra.");
    }
    emit cambiato();
}

void BackupAutomaticoViewModel::controlla()
{
    if (!attivo())
        return;
    const QDate oggi = dataOggi();
    // Una data futura vuol dire che l'orologio è stato corretto: si rifà la copia.
    if (m_ultima.isValid() && m_ultima <= oggi && m_ultima.daysTo(oggi) < giorniTraLeCopie) {
        emit cambiato(); // il testo «giorni fa» può essere cambiato
        return;
    }
    copiaOra();
}

} // namespace bilancio
