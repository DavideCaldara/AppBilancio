#pragma once

#include "dominio/entita.h"
#include "dominio/repository.h"
#include "viewmodel/modellocategorie.h"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

#include <vector>

namespace bilancio {

class ServizioCategorie;
class ServizioMovimenti;

// Modulo «Aggiungi / modifica movimento» (sezione 8): tipo, importo composto
// cifra per cifra, descrizione con autocompletamento, categoria a chip,
// data, direzione del trasferimento, nota ed esclusione dalle statistiche.
class ModuloMovimentoViewModel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Creato dal C++")

    Q_PROPERTY(bool modifica READ modifica NOTIFY moduloCambiato)
    Q_PROPERTY(qint64 idMovimento READ idMovimento NOTIFY moduloCambiato)
    Q_PROPERTY(QString tipo READ tipo WRITE setTipo NOTIFY moduloCambiato)
    Q_PROPERTY(QString importoTesto READ importoTesto WRITE setImportoTesto NOTIFY moduloCambiato)
    Q_PROPERTY(bool importoValido READ importoValido NOTIFY moduloCambiato)
    Q_PROPERTY(QString descrizione READ descrizione WRITE setDescrizione NOTIFY moduloCambiato)
    Q_PROPERTY(QStringList suggerimenti READ suggerimenti NOTIFY suggerimentiCambiati)
    Q_PROPERTY(QString dataIso READ dataIso WRITE setDataIso NOTIFY moduloCambiato)
    Q_PROPERTY(QString dataTesto READ dataTesto NOTIFY moduloCambiato)
    Q_PROPERTY(qint64 categoriaId READ categoriaId WRITE setCategoriaId NOTIFY moduloCambiato)
    Q_PROPERTY(ModelloCategorie *categorie READ categorie CONSTANT)
    Q_PROPERTY(bool versoInvestimenti READ versoInvestimenti WRITE setVersoInvestimenti NOTIFY moduloCambiato)
    Q_PROPERTY(QString descrizioneVersamento READ descrizioneVersamento NOTIFY moduloCambiato)
    Q_PROPERTY(QString descrizionePrelievo READ descrizionePrelievo NOTIFY moduloCambiato)
    Q_PROPERTY(QString nota READ nota WRITE setNota NOTIFY moduloCambiato)
    Q_PROPERTY(bool esclusa READ esclusa WRITE setEsclusa NOTIFY moduloCambiato)
    Q_PROPERTY(QString errori READ errori NOTIFY moduloCambiato)

public:
    ModuloMovimentoViewModel(ServizioMovimenti &movimenti, ServizioCategorie &categorie, QObject *parent = nullptr);

    bool modifica() const { return m_movimento.id != 0; }
    qint64 idMovimento() const { return m_movimento.id; }
    QString tipo() const;
    void setTipo(const QString &tipo);
    QString importoTesto() const { return m_importoTesto; }
    void setImportoTesto(const QString &testo);
    bool importoValido() const;
    QString descrizione() const { return m_descrizione; }
    void setDescrizione(const QString &descrizione);
    QStringList suggerimenti() const { return m_testiSuggerimenti; }
    QString dataIso() const { return QString::fromStdString(m_data.iso()); }
    void setDataIso(const QString &dataIso);
    QString dataTesto() const;
    qint64 categoriaId() const { return m_categoriaId; }
    void setCategoriaId(qint64 id);
    ModelloCategorie *categorie() { return &m_categorie; }
    bool versoInvestimenti() const { return m_versoInvestimenti; }
    void setVersoInvestimenti(bool verso);
    QString descrizioneVersamento() const;
    QString descrizionePrelievo() const;
    QString nota() const { return m_nota; }
    void setNota(const QString &nota);
    bool esclusa() const { return m_esclusa; }
    void setEsclusa(bool esclusa);
    QString errori() const { return m_errori; }

    // Prepara il modulo per un movimento nuovo (uscita, data di oggi).
    Q_INVOKABLE void nuovo();
    // Carica un movimento esistente; falso se non esiste.
    Q_INVOKABLE bool carica(qint64 id);

    // Tastierino: cifre e virgola si aggiungono in coda, uno alla volta.
    Q_INVOKABLE void aggiungiCarattere(const QString &carattere);
    Q_INVOKABLE void cancellaCarattere();

    Q_INVOKABLE void scegliSuggerimento(int indice);
    Q_INVOKABLE void spostaData(int giorni);

    // Salva; in caso di successo emette salvato(). Con «aggiungi un altro»
    // il modulo si svuota ma conserva tipo e data.
    Q_INVOKABLE bool salva();
    Q_INVOKABLE bool salvaEAggiungiAltro();

signals:
    void moduloCambiato();
    void suggerimentiCambiati();
    void salvato(const QString &dataIso);

private:
    void caricaConti();
    void caricaCategorie();
    void aggiornaSuggerimenti();
    void azzera(bool conservaTipoEData);
    bool salvaInterno();

    ServizioMovimenti &m_servizioMovimenti;
    ServizioCategorie &m_servizioCategorie;

    Movimento m_movimento; // quello caricato, per i campi che il modulo non tocca
    TipoMovimento m_tipo = TipoMovimento::Uscita;
    QString m_importoTesto;
    QString m_descrizione;
    Data m_data;
    qint64 m_categoriaId = 0;
    bool m_versoInvestimenti = true;
    QString m_nota;
    bool m_esclusa = false;
    QString m_errori;

    Id m_contoCorrente = 0;
    Id m_contoInvestimenti = 0;
    QString m_nomeContoCorrente;
    QString m_nomeContoInvestimenti;

    ModelloCategorie m_categorie;
    std::vector<DescrizioneUsata> m_suggerimenti;
    QStringList m_testiSuggerimenti;
};

} // namespace bilancio
