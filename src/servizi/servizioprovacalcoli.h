#pragma once

#include "dominio/orologio.h"
#include "dominio/repository.h"

#include <functional>
#include <memory>
#include <string>

namespace bilancio {

// Prova a mano della tappa M1: su un archivio nuovo e vuoto (in memoria)
// applica le migrazioni, registra un piccolo insieme di movimenti INVENTATI,
// calcola saldi e riepiloghi e restituisce un resoconto testuale da
// confrontare con i valori attesi calcolati a mano.
// È uno strumento provvisorio: verrà tolto quando arriva la home vera (M4).
class ServizioProvaCalcoli
{
public:
    using CreaArchivioVuoto = std::function<std::unique_ptr<Archivio>(const Orologio &)>;

    explicit ServizioProvaCalcoli(CreaArchivioVuoto creaArchivioVuoto)
        : m_creaArchivioVuoto(std::move(creaArchivioVuoto)) {}

    std::string esegui();

private:
    CreaArchivioVuoto m_creaArchivioVuoto;
};

} // namespace bilancio
