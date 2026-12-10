#pragma once

#include "dominio/orologio.h"
#include "dominio/repository.h"

#include <functional>
#include <memory>
#include <string>

namespace bilancio {

// Prova dei calcoli, dalle impostazioni o con «--prova-calcoli»: su un archivio nuovo e vuoto (in memoria)
// applica le migrazioni, registra un piccolo insieme di movimenti INVENTATI,
// calcola saldi e riepiloghi e restituisce un resoconto testuale da
// confrontare con i valori attesi calcolati a mano (documentazione/setup-nuovo-pc.md,
// sezione 3.3).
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
