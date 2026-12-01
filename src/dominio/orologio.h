#pragma once

#include "dominio/data.h"

#include <string>
#include <utility>

namespace bilancio {

// Fonte del tempo iniettabile: il dominio non legge mai l'orologio di sistema.
class Orologio
{
public:
    virtual ~Orologio() = default;

    // Data locale di oggi.
    virtual Data oggi() const = 0;
    // Istante attuale in UTC, formato ISO 8601 con millisecondi: «2026-12-01T13:45:12.345Z».
    virtual std::string istanteUtc() const = 0;
};

// Orologio fermo su un istante dato: per dati di prova e verifiche.
class OrologioFisso final : public Orologio
{
public:
    OrologioFisso(Data oggi, std::string istanteUtc)
        : m_oggi(oggi), m_istanteUtc(std::move(istanteUtc)) {}

    Data oggi() const override { return m_oggi; }
    std::string istanteUtc() const override { return m_istanteUtc; }

private:
    Data m_oggi;
    std::string m_istanteUtc;
};

} // namespace bilancio
