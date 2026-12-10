#pragma once

#include "dominio/entita.h"
#include "dominio/repository.h"
#include "viewmodel/modellocategorie.h"
#include "viewmodel/modellospese.h"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <vector>

namespace bilancio {

class ServizioBenzina;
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
    Q_PROPERTY(bilancio::ModelloCategorie *categorie READ categorie CONSTANT)
    Q_PROPERTY(bool versoInvestimenti READ versoInvestimenti WRITE setVersoInvestimenti NOTIFY moduloCambiato)
    // Strumenti tra cui scegliere: idStrumento, nome, esterno. Lo 0 è «nessuno strumento».
    Q_PROPERTY(QVariantList strumenti READ strumenti NOTIFY moduloCambiato)
    Q_PROPERTY(qint64 strumentoId READ strumentoId WRITE setStrumentoId NOTIFY moduloCambiato)
    Q_PROPERTY(QString descrizioneVersamento READ descrizioneVersamento NOTIFY moduloCambiato)
    Q_PROPERTY(QString descrizionePrelievo READ descrizionePrelievo NOTIFY moduloCambiato)
    Q_PROPERTY(QString nota READ nota WRITE setNota NOTIFY moduloCambiato)
    Q_PROPERTY(bool esclusa READ esclusa WRITE setEsclusa NOTIFY moduloCambiato)
    Q_PROPERTY(QString errori READ errori NOTIFY moduloCambiato)
    Q_PROPERTY(QString avvisi READ avvisi NOTIFY moduloCambiato)
    Q_PROPERTY(qint64 rimborsaId READ rimborsaId NOTIFY moduloCambiato)
    Q_PROPERTY(QString rimborsaTesto READ rimborsaTesto NOTIFY moduloCambiato)
    Q_PROPERTY(bilancio::ModelloSpese *spese READ spese CONSTANT)
    // Registro benzina: per un'uscita di carburante, km del contachilometri e
    // litri (facoltativi); al salvataggio diventano un rifornimento collegato.
    Q_PROPERTY(bool carburante READ carburante NOTIFY moduloCambiato)
    Q_PROPERTY(QString kmTesto READ kmTesto WRITE setKmTesto NOTIFY moduloCambiato)
    Q_PROPERTY(QString litriTesto READ litriTesto WRITE setLitriTesto NOTIFY moduloCambiato)

public:
    ModuloMovimentoViewModel(ServizioMovimenti &movimenti, ServizioCategorie &categorie, ServizioBenzina &benzina,
                             QObject *parent = nullptr);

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
    QVariantList strumenti() const { return m_strumenti; }
    qint64 strumentoId() const { return m_strumentoId; }
    void setStrumentoId(qint64 id);
    QString descrizioneVersamento() const;
    QString descrizionePrelievo() const;
    QString nota() const { return m_nota; }
    void setNota(const QString &nota);
    bool esclusa() const { return m_esclusa; }
    void setEsclusa(bool esclusa);
    QString errori() const { return m_errori; }
    QString avvisi() const { return m_avvisi; }
    qint64 rimborsaId() const { return m_rimborsaId; }
    QString rimborsaTesto() const { return m_rimborsaTesto; }
    ModelloSpese *spese() { return &m_spese; }
    bool carburante() const { return m_carburante; }
    QString kmTesto() const { return m_kmTesto; }
    void setKmTesto(const QString &testo);
    QString litriTesto() const { return m_litriTesto; }
    void setLitriTesto(const QString &testo);

    // Prepara il modulo per un movimento nuovo (uscita, data di oggi).
    Q_INVOKABLE void nuovo();
    // Carica un movimento esistente; falso se non esiste.
    Q_INVOKABLE bool carica(qint64 id);

    // Tastierino: cifre e virgola si aggiungono in coda, uno alla volta.
    Q_INVOKABLE void aggiungiCarattere(const QString &carattere);
    Q_INVOKABLE void cancellaCarattere();

    Q_INVOKABLE void scegliSuggerimento(int indice);

    // Rimborsi: nuovo rimborso già collegato a una spesa (entrata, categoria
    // Rimborsi, data di oggi), oppure collegamento manuale scelto da un elenco.
    Q_INVOKABLE void nuovoRimborsoDi(qint64 idSpesa);
    Q_INVOKABLE void cercaSpese(const QString &testo);
    Q_INVOKABLE void collegaSpesa(qint64 idSpesa);
    Q_INVOKABLE void scollegaSpesa();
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
    void aggiornaAvvisi();
    // Da chiamare quando cambiano tipo o categoria.
    void aggiornaCarburante();
    Movimento movimentoDalModulo() const;

    ServizioMovimenti &m_servizioMovimenti;
    ServizioCategorie &m_servizioCategorie;
    ServizioBenzina &m_servizioBenzina;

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
    QString m_avvisi;
    Id m_rimborsaId = 0;
    QString m_rimborsaTesto;
    bool m_carburante = false; // uscita nella categoria del carburante
    QString m_kmTesto;
    QString m_litriTesto;
    std::optional<Rifornimento> m_rifornimento; // quello collegato al movimento caricato

    // Il rifornimento da salvare con il movimento, o vuoto se non ci sono km.
    // In errori i problemi di km e litri.
    std::optional<Rifornimento> rifornimentoDalModulo(const Movimento &movimento, QStringList &errori) const;

    Id m_contoCorrente = 0;
    Id m_contoInvestimenti = 0;
    QString m_nomeContoCorrente;
    QString m_nomeContoInvestimenti;
    QVariantList m_strumenti;
    std::vector<Strumento> m_elencoStrumenti;
    qint64 m_strumentoId = 0;
    const Strumento *strumentoScelto() const;

    ModelloCategorie m_categorie;
    ModelloSpese m_spese;
    std::vector<DescrizioneUsata> m_suggerimenti;
    QStringList m_testiSuggerimenti;
};

} // namespace bilancio
