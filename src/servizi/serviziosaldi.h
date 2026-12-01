#pragma once

#include "dominio/calcolosaldi.h"
#include "dominio/repository.h"

#include <string>
#include <vector>

namespace bilancio {

struct RiepilogoMese
{
    Mese mese;
    RiepilogoPeriodo totali;
    Denaro saldoInizio; // saldo a fine del mese precedente
    Denaro saldoFine;   // liquidità disponibile a fine mese
};

// Riepilogo mensile per gruppo e categoria (come il riepilogo a lato del foglio).
struct VoceRiepilogoCategoria
{
    std::string nome;
    int movimenti = 0;
    Denaro lordo;
    Denaro rimborsi;
    Denaro netto;
};

struct GruppoRiepilogo
{
    std::string nome;
    std::string colore;
    int movimenti = 0;
    Denaro totale; // somma dei netti delle sue categorie
    std::vector<VoceRiepilogoCategoria> categorie; // dalla più alta
};

struct RiepilogoCategorie
{
    Mese mese;
    RiepilogoPeriodo totali;               // gli stessi numeri della home
    std::vector<GruppoRiepilogo> uscite;   // dal gruppo più alto
    std::vector<GruppoRiepilogo> entrate;
    Denaro totaleUscite;                   // = totali.usciteEffettive
    Denaro totaleEntrate;                  // = totali.entrate
};

// Casi d'uso di calcolo: saldo di un conto e riepiloghi mensili.
class ServizioSaldi
{
public:
    explicit ServizioSaldi(Archivio &archivio) : m_archivio(archivio) {}

    // Solleva ErroreDati se il conto non esiste.
    Denaro saldoConto(Id contoId, Data finoA);
    RiepilogoMese riepilogoMese(Id contoId, Mese mese);
    RiepilogoCategorie riepilogoCategorie(Id contoId, Mese mese);
    // Riepiloghi dei mesi che terminano con ultimo (compreso), dal più vecchio.
    std::vector<RiepilogoMese> andamento(Id contoId, Mese ultimo, int mesi);

private:
    Conto conto(Id contoId);

    Archivio &m_archivio;
};

} // namespace bilancio
