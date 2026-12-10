#pragma once

#include "dominio/entita.h"
#include "servizi/serviziomovimenti.h"

#include <QString>
#include <QVariantList>

#include <optional>
#include <utility>
#include <vector>

namespace bilancio {

// Conti e strumenti tra cui scegliere nei moduli del movimento e della regola.
struct ContiModulo
{
    Id corrente = 0;
    Id investimenti = 0;
    QString nomeCorrente;
    QString nomeInvestimenti;
    std::vector<Strumento> strumenti;
    QVariantList vociStrumenti; // per QML: idStrumento, nome, esterno
};

// Gli strumenti sono quelli attivi, più strumentoInUso anche se chiuso.
inline ContiModulo leggiContiModulo(ServizioMovimenti &servizio, std::optional<Id> strumentoInUso)
{
    ContiModulo conti;
    for (const Conto &conto : servizio.conti()) {
        if (conto.principale) {
            conti.corrente = conto.id;
            conti.nomeCorrente = QString::fromStdString(conto.nome);
        } else if (conto.tipo == TipoConto::Investimenti && conti.investimenti == 0) {
            conti.investimenti = conto.id;
            conti.nomeInvestimenti = QString::fromStdString(conto.nome);
        }
    }
    for (Strumento &strumento : servizio.strumenti(true)) {
        if (strumento.archiviato && strumento.id != strumentoInUso)
            continue;
        conti.vociStrumenti.append(QVariantMap{
            {QStringLiteral("idStrumento"), QVariant::fromValue<qint64>(strumento.id)},
            {QStringLiteral("nome"), QString::fromStdString(strumento.nome)},
            {QStringLiteral("esterno"), strumento.custodia == Custodia::Esterno},
        });
        conti.strumenti.push_back(std::move(strumento));
    }
    return conti;
}

} // namespace bilancio
