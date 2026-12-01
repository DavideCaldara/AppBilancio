#pragma once

#include "dominio/calcolosaldi.h"
#include "dominio/repository.h"

namespace bilancio {

struct RiepilogoMese
{
    Mese mese;
    RiepilogoPeriodo totali;
    Denaro saldoInizio; // saldo a fine del mese precedente
    Denaro saldoFine;   // liquidità disponibile a fine mese
};

// Casi d'uso di calcolo: saldo di un conto e riepilogo mensile.
class ServizioSaldi
{
public:
    explicit ServizioSaldi(Archivio &archivio) : m_archivio(archivio) {}

    // Solleva ErroreDati se il conto non esiste.
    Denaro saldoConto(Id contoId, Data finoA);
    RiepilogoMese riepilogoMese(Id contoId, Mese mese);

private:
    Conto conto(Id contoId);

    Archivio &m_archivio;
};

} // namespace bilancio
