#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <string>
#include <vector>

namespace bilancio {

class ServizioCategorie;

// Gestione delle categorie dalle impostazioni (sezione 7): gruppi e categorie
// di uscita o di entrata, da aggiungere, rinominare, riordinare, archiviare ed
// eliminare. Le azioni restituiscono vero se riuscite; l'errore è in «esito».
class CategorieViewModel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Creato dal C++")

    // Vero per le categorie di entrata, falso per quelle di uscita.
    Q_PROPERTY(bool entrate READ entrate WRITE setEntrate NOTIFY elencoCambiato)
    Q_PROPERTY(bool mostraArchiviate READ mostraArchiviate WRITE setMostraArchiviate NOTIFY elencoCambiato)
    // Gruppi: { id, nome, colore, archiviata, inUso, categorie: [{ id, nome, icona, archiviata, inUso }] }.
    Q_PROPERTY(QVariantList gruppi READ gruppi NOTIFY elencoCambiato)
    // Quante voci archiviate ci sono (anche se nascoste).
    Q_PROPERTY(int archiviate READ archiviate NOTIFY elencoCambiato)
    Q_PROPERTY(QString esito READ esito NOTIFY esitoCambiato)
    Q_PROPERTY(QStringList coloriProposti READ coloriProposti CONSTANT)
    Q_PROPERTY(QStringList iconeDisponibili READ iconeDisponibili CONSTANT)

public:
    explicit CategorieViewModel(ServizioCategorie &servizio, QObject *parent = nullptr);

    bool entrate() const { return m_entrate; }
    void setEntrate(bool entrate);
    bool mostraArchiviate() const { return m_mostraArchiviate; }
    void setMostraArchiviate(bool mostra);
    QVariantList gruppi() const { return m_gruppi; }
    int archiviate() const { return m_archiviate; }
    QString esito() const { return m_esito; }
    QStringList coloriProposti() const;
    QStringList iconeDisponibili() const;

    Q_INVOKABLE void aggiorna();
    Q_INVOKABLE bool aggiungiGruppo(const QString &nome, const QString &colore);
    Q_INVOKABLE bool aggiungiCategoria(qint64 gruppoId, const QString &nome, const QString &icona);
    Q_INVOKABLE bool rinomina(qint64 id, const QString &nome);
    Q_INVOKABLE bool impostaColore(qint64 gruppoId, const QString &colore);
    Q_INVOKABLE bool impostaIcona(qint64 categoriaId, const QString &icona);
    Q_INVOKABLE void sposta(qint64 id, int verso);
    Q_INVOKABLE void archivia(qint64 id, bool archiviata);
    Q_INVOKABLE bool elimina(qint64 id);
    Q_INVOKABLE void azzeraEsito();

signals:
    void elencoCambiato();
    void esitoCambiato();
    // Le categorie sono cambiate: le altre schermate vanno riaggiornate.
    void categorieCambiate();

private:
    // Applica l'esito di un'azione: errori in «esito», altrimenti aggiorna l'elenco.
    bool concludi(const std::vector<std::string> &errori);

    ServizioCategorie &m_servizio;
    bool m_entrate = false;
    bool m_mostraArchiviate = false;
    QVariantList m_gruppi;
    int m_archiviate = 0;
    QString m_esito;
};

} // namespace bilancio
