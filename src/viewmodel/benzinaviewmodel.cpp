#include "viewmodel/benzinaviewmodel.h"

#include "servizi/serviziobenzina.h"
#include "viewmodel/formato.h"

#include <QLocale>

#include <algorithm>

namespace bilancio {

namespace {

// Numero di km da un testo come «58.691» o «58691»; vuoto se non valido.
std::optional<qint64> leggiKm(QString testo)
{
    testo.remove(QLatin1Char('.')).remove(QLatin1Char(' ')).remove(QStringLiteral("km"), Qt::CaseInsensitive);
    bool ok = false;
    const qint64 valore = testo.trimmed().toLongLong(&ok);
    return ok ? std::optional<qint64>(valore) : std::nullopt;
}

// Litri da «45,3» o «45.3»; vuoto se il testo è vuoto, nullopt+errore se non valido.
std::optional<double> leggiLitri(QString testo, bool &valido)
{
    testo = testo.trimmed().replace(QLatin1Char(','), QLatin1Char('.'));
    valido = true;
    if (testo.isEmpty())
        return std::nullopt;
    bool ok = false;
    const double valore = testo.toDouble(&ok);
    valido = ok;
    return ok ? std::optional<double>(valore) : std::nullopt;
}

} // namespace

QString BenzinaViewModel::km(qint64 valore)
{
    return QLocale().toString(valore) + QStringLiteral(" km");
}

BenzinaViewModel::BenzinaViewModel(ServizioBenzina &servizio, QObject *parent)
    : QObject(parent)
    , m_servizio(servizio)
{
}

void BenzinaViewModel::aggiorna()
{
    m_righe.clear();
    m_mesi.clear();
    try {
        const RegistroBenzina registro = m_servizio.registro();
        const RiepilogoBenzina &r = registro.riepilogo;
        m_rifornimenti = r.rifornimenti;
        m_contachilometri.clear();
        m_contachilometriNota.clear();
        m_contachilometriTesto.clear();
        if (const std::optional<Contachilometri> attuale = m_servizio.contachilometri()) {
            const QString quando = QLocale().toString(formato::data(attuale->data), QStringLiteral("d MMMM yyyy"));
            m_contachilometri = km(attuale->km);
            m_contachilometriNota = attuale->daRifornimento ? tr("Dal rifornimento del %1").arg(quando)
                                                            : tr("Aggiornato il %1").arg(quando);
            m_contachilometriTesto = QString::number(attuale->km);
        }
        m_costoMedio = r.costoMedioPer100Km ? formato::importo(*r.costoMedioPer100Km) : QStringLiteral("—");
        m_kmMedi = r.kmMediTraPieni ? km(*r.kmMediTraPieni) : QStringLiteral("—");
        m_ultimo.clear();

        for (auto it = registro.righe.rbegin(); it != registro.righe.rend(); ++it) {
            const Rifornimento &f = it->rifornimento;
            const QDate data = formato::data(f.data);
            if (m_ultimo.isEmpty())
                m_ultimo = tr("%1 · %2").arg(QLocale().toString(data, QStringLiteral("d MMMM yyyy")), km(f.kmTotali));
            m_righe.append(QVariantMap{
                {QStringLiteral("id"), QVariant::fromValue<qint64>(f.id)},
                {QStringLiteral("data"), QLocale().toString(data, QStringLiteral("d MMM yyyy"))},
                {QStringLiteral("dataIso"), QString::fromStdString(f.data.iso())},
                {QStringLiteral("km"), km(f.kmTotali)},
                {QStringLiteral("kmTesto"), QString::number(f.kmTotali)},
                {QStringLiteral("kmParziali"), it->kmParziali ? QStringLiteral("+") + km(*it->kmParziali) : QString()},
                {QStringLiteral("importo"), formato::importo(f.importo)},
                {QStringLiteral("importoTesto"), QString::fromStdString(f.importo.formattaSenzaSimbolo())},
                {QStringLiteral("costo100"), it->costoPer100Km ? tr("%1 ogni 100 km").arg(formato::importo(*it->costoPer100Km)) : QString()},
                {QStringLiteral("litriTesto"), f.litri ? QLocale().toString(*f.litri, 'f', 2) : QString()},
                {QStringLiteral("nota"), f.nota ? QString::fromStdString(*f.nota) : QString()},
                {QStringLiteral("collegato"), f.movimentoId.has_value()},
            });
        }

        const Data oggi = m_servizio.oggi();
        m_oggiIso = QString::fromStdString(oggi.iso());
        const auto spese = m_servizio.spesaMensile(Mese::di(oggi), 12);
        Denaro massimo;
        for (const auto &[mese, importo] : spese)
            massimo = std::max(massimo, importo);
        for (const auto &[mese, importo] : spese) {
            const QString nome = QLocale().monthName(mese.mese, QLocale::ShortFormat);
            m_mesi.append(QVariantMap{
                {QStringLiteral("etichetta"), formato::maiuscolaIniziale(nome).left(3)},
                {QStringLiteral("importo"), formato::importo(importo)},
                {QStringLiteral("altezza"), massimo.positivo()
                     ? static_cast<double>(importo.centesimi()) / static_cast<double>(massimo.centesimi()) : 0.0},
                {QStringLiteral("titolo"), formato::titoloMese(mese)},
            });
        }
    } catch (const std::exception &errore) {
        m_esito = tr("Impossibile leggere il registro: %1").arg(QString::fromUtf8(errore.what()));
        emit esitoCambiato();
    }
    emit datiCambiati();
}

bool BenzinaViewModel::salva(qint64 id, const QString &dataIso, const QString &kmTesto, const QString &importoTesto,
                             const QString &litriTesto, const QString &nota)
{
    Rifornimento rifornimento;
    if (id != 0) {
        for (const RigaRegistro &riga : m_servizio.registro().righe)
            if (riga.rifornimento.id == id)
                rifornimento = riga.rifornimento;
    }
    const std::optional<Data> data = Data::daIso(dataIso.toStdString());
    const std::optional<qint64> chilometri = leggiKm(kmTesto);
    const std::optional<Denaro> importo = Denaro::analizza(importoTesto.toStdString());
    bool litriValidi = true;
    const std::optional<double> litri = leggiLitri(litriTesto, litriValidi);
    if (!data || !chilometri || !importo || !litriValidi) {
        m_esito = !chilometri ? tr("Scrivi i km del contachilometri, solo cifre.")
                : !importo ? tr("Scrivi un importo valido.")
                : !litriValidi ? tr("I litri non sono un numero valido.")
                : tr("Data non valida.");
        emit esitoCambiato();
        return false;
    }
    rifornimento.data = *data;
    rifornimento.kmTotali = *chilometri;
    rifornimento.importo = *importo;
    rifornimento.litri = litri;
    rifornimento.nota = nota.trimmed().isEmpty() ? std::nullopt : std::optional<std::string>(nota.trimmed().toStdString());

    std::vector<std::string> errori;
    try {
        errori = m_servizio.salva(rifornimento);
    } catch (const std::exception &errore) {
        errori.emplace_back(errore.what());
    }
    if (!errori.empty()) {
        m_esito = QString::fromStdString(errori.front());
        emit esitoCambiato();
        return false;
    }
    azzeraEsito();
    aggiorna();
    return true;
}

bool BenzinaViewModel::elimina(qint64 id)
{
    try {
        m_servizio.elimina(id);
    } catch (const std::exception &errore) {
        m_esito = QString::fromUtf8(errore.what());
        emit esitoCambiato();
        return false;
    }
    azzeraEsito();
    aggiorna();
    return true;
}

bool BenzinaViewModel::aggiornaKm(const QString &kmTesto)
{
    const std::optional<qint64> chilometri = leggiKm(kmTesto);
    std::vector<std::string> errori;
    if (!chilometri) {
        errori.emplace_back(tr("Scrivi i km del contachilometri, solo cifre.").toStdString());
    } else {
        try {
            errori = m_servizio.aggiornaContachilometri(*chilometri);
        } catch (const std::exception &errore) {
            errori.emplace_back(errore.what());
        }
    }
    if (!errori.empty()) {
        m_esito = QString::fromStdString(errori.front());
        emit esitoCambiato();
        return false;
    }
    azzeraEsito();
    aggiorna();
    return true;
}

void BenzinaViewModel::azzeraEsito()
{
    if (m_esito.isEmpty())
        return;
    m_esito.clear();
    emit esitoCambiato();
}

} // namespace bilancio
