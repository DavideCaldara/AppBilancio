#pragma once

#include "dominio/orologio.h"
#include "dominio/repository.h"

#include <string>
#include <vector>

namespace bilancio {

// Una riconciliazione con il confronto rispetto al saldo calcolato dall'app.
struct VoceRiconciliazione
{
    Riconciliazione riconciliazione;
    Denaro saldoCalcolato; // a fine giornata della data della riconciliazione
    Denaro discrepanza;    // saldo calcolato − saldo reale
};

// Riconciliazione del conto corrente principale con il saldo reale della banca.
class ServizioRiconciliazione
{
public:
    ServizioRiconciliazione(Archivio &archivio, const Orologio &orologio)
        : m_archivio(archivio), m_orologio(orologio) {}

    Data oggi() const { return m_orologio.oggi(); }

    // Confronto senza salvare: saldo calcolato alla data e discrepanza.
    VoceRiconciliazione anteprima(Data data, Denaro saldoReale);

    // Riconciliazioni registrate, dalla più recente, ciascuna confrontata con il
    // saldo calcolato oggi per quella data (cambia se si correggono i movimenti).
    std::vector<VoceRiconciliazione> storico();

    // Registra il saldo reale a una data. Restituisce gli errori (vuoto = salvata).
    std::vector<std::string> registra(Data data, Denaro saldoReale, const std::string &nota);
    void elimina(Id id);

private:
    Conto contoPrincipale();
    Denaro saldoCalcolato(const Conto &conto, Data data);

    Archivio &m_archivio;
    const Orologio &m_orologio;
};

} // namespace bilancio
