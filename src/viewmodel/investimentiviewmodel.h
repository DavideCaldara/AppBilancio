#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

namespace bilancio {

class ServizioInvestimenti;

// Sezione «Investimenti»: patrimonio e strumenti con valore, versato e rendimento.
class InvestimentiViewModel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Creato dal C++")

    Q_PROPERTY(bool includiEsterni READ includiEsterni WRITE setIncludiEsterni NOTIFY datiCambiati)
    Q_PROPERTY(QString patrimonio READ patrimonio NOTIFY datiCambiati)
    Q_PROPERTY(QString liquidita READ liquidita NOTIFY datiCambiati)
    Q_PROPERTY(QString contoInvestimenti READ contoInvestimenti NOTIFY datiCambiati)
    Q_PROPERTY(QString esterni READ esterni NOTIFY datiCambiati)
    // Strumenti: idStrumento, nome, tipo, esterno, archiviato, valore, versato,
    // rendimento, percentuale, segno (-1/0/+1), ultimaValutazione.
    Q_PROPERTY(QVariantList strumenti READ strumenti NOTIFY datiCambiati)
    Q_PROPERTY(QString notaSenzaStrumento READ notaSenzaStrumento NOTIFY datiCambiati)
    Q_PROPERTY(QString errori READ errori NOTIFY datiCambiati)

public:
    explicit InvestimentiViewModel(ServizioInvestimenti &servizio, QObject *parent = nullptr);

    bool includiEsterni() const { return m_includiEsterni; }
    void setIncludiEsterni(bool includi);
    QString patrimonio() const { return m_patrimonio; }
    QString liquidita() const { return m_liquidita; }
    QString contoInvestimenti() const { return m_contoInvestimenti; }
    QString esterni() const { return m_esterni; }
    QVariantList strumenti() const { return m_strumenti; }
    QString notaSenzaStrumento() const { return m_notaSenzaStrumento; }
    QString errori() const { return m_errori; }

    Q_INVOKABLE void aggiorna();

signals:
    void datiCambiati();

private:
    ServizioInvestimenti &m_servizio;
    bool m_includiEsterni = false;
    QString m_patrimonio;
    QString m_liquidita;
    QString m_contoInvestimenti;
    QString m_esterni;
    QVariantList m_strumenti;
    QString m_notaSenzaStrumento;
    QString m_errori;
};

} // namespace bilancio
