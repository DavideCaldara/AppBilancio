#include "viewmodel/categorieviewmodel.h"

#include "servizi/serviziocategorie.h"

namespace bilancio {

CategorieViewModel::CategorieViewModel(ServizioCategorie &servizio, QObject *parent)
    : QObject(parent)
    , m_servizio(servizio)
{
}

void CategorieViewModel::setEntrate(bool entrate)
{
    if (entrate == m_entrate)
        return;
    m_entrate = entrate;
    azzeraEsito();
    aggiorna();
}

void CategorieViewModel::setMostraArchiviate(bool mostra)
{
    if (mostra == m_mostraArchiviate)
        return;
    m_mostraArchiviate = mostra;
    aggiorna();
}

QStringList CategorieViewModel::coloriProposti() const
{
    QStringList colori;
    for (const std::string &colore : ServizioCategorie::coloriProposti())
        colori.append(QString::fromStdString(colore));
    return colori;
}

QStringList CategorieViewModel::iconeDisponibili() const
{
    QStringList icone;
    for (const std::string &icona : ServizioCategorie::iconeDisponibili())
        icone.append(QString::fromStdString(icona));
    return icone;
}

void CategorieViewModel::aggiorna()
{
    m_gruppi.clear();
    m_archiviate = 0;
    try {
        for (const GruppoGestito &gruppo : m_servizio.gestione(m_entrate ? Natura::Entrata : Natura::Uscita)) {
            if (gruppo.gruppo.archiviata)
                ++m_archiviate;
            QVariantList categorie;
            for (const CategoriaGestita &voce : gruppo.categorie) {
                if (voce.categoria.archiviata)
                    ++m_archiviate;
                if (voce.categoria.archiviata && !m_mostraArchiviate)
                    continue;
                categorie.append(QVariantMap{
                    {QStringLiteral("id"), QVariant::fromValue<qint64>(voce.categoria.id)},
                    {QStringLiteral("nome"), QString::fromStdString(voce.categoria.nome)},
                    {QStringLiteral("icona"), QString::fromStdString(voce.categoria.icona.value_or(std::string()))},
                    {QStringLiteral("archiviata"), voce.categoria.archiviata},
                    {QStringLiteral("inUso"), voce.inUso},
                });
            }
            if (gruppo.gruppo.archiviata && !m_mostraArchiviate)
                continue;
            m_gruppi.append(QVariantMap{
                {QStringLiteral("id"), QVariant::fromValue<qint64>(gruppo.gruppo.id)},
                {QStringLiteral("nome"), QString::fromStdString(gruppo.gruppo.nome)},
                {QStringLiteral("colore"), QString::fromStdString(gruppo.gruppo.colore.value_or(std::string()))},
                {QStringLiteral("archiviata"), gruppo.gruppo.archiviata},
                {QStringLiteral("inUso"), gruppo.inUso},
                {QStringLiteral("categorie"), categorie},
            });
        }
    } catch (const std::exception &errore) {
        m_esito = tr("Impossibile leggere le categorie: %1").arg(QString::fromUtf8(errore.what()));
        emit esitoCambiato();
    }
    emit elencoCambiato();
}

bool CategorieViewModel::concludi(const std::vector<std::string> &errori)
{
    if (!errori.empty()) {
        m_esito = QString::fromStdString(errori.front());
        emit esitoCambiato();
        return false;
    }
    azzeraEsito();
    aggiorna();
    emit categorieCambiate();
    return true;
}

bool CategorieViewModel::aggiungiGruppo(const QString &nome, const QString &colore)
{
    try {
        return concludi(m_servizio.aggiungiGruppo(nome.toStdString(), m_entrate ? Natura::Entrata : Natura::Uscita,
                                                  colore.toStdString()));
    } catch (const std::exception &errore) {
        return concludi({errore.what()});
    }
}

bool CategorieViewModel::aggiungiCategoria(qint64 gruppoId, const QString &nome, const QString &icona)
{
    try {
        return concludi(m_servizio.aggiungiCategoria(gruppoId, nome.toStdString(), icona.toStdString()));
    } catch (const std::exception &errore) {
        return concludi({errore.what()});
    }
}

bool CategorieViewModel::rinomina(qint64 id, const QString &nome)
{
    try {
        return concludi(m_servizio.rinomina(id, nome.toStdString()));
    } catch (const std::exception &errore) {
        return concludi({errore.what()});
    }
}

bool CategorieViewModel::impostaColore(qint64 gruppoId, const QString &colore)
{
    try {
        return concludi(m_servizio.impostaColore(gruppoId, colore.toStdString()));
    } catch (const std::exception &errore) {
        return concludi({errore.what()});
    }
}

bool CategorieViewModel::impostaIcona(qint64 categoriaId, const QString &icona)
{
    try {
        return concludi(m_servizio.impostaIcona(categoriaId, icona.toStdString()));
    } catch (const std::exception &errore) {
        return concludi({errore.what()});
    }
}

void CategorieViewModel::sposta(qint64 id, int verso)
{
    try {
        concludi(m_servizio.sposta(id, verso));
    } catch (const std::exception &errore) {
        concludi({errore.what()});
    }
}

void CategorieViewModel::archivia(qint64 id, bool archiviata)
{
    try {
        concludi(m_servizio.archivia(id, archiviata));
    } catch (const std::exception &errore) {
        concludi({errore.what()});
    }
}

bool CategorieViewModel::elimina(qint64 id)
{
    try {
        return concludi(m_servizio.elimina(id));
    } catch (const std::exception &errore) {
        return concludi({errore.what()});
    }
}

void CategorieViewModel::azzeraEsito()
{
    if (m_esito.isEmpty())
        return;
    m_esito.clear();
    emit esitoCambiato();
}

} // namespace bilancio
