#pragma once

#include "dominio/orologio.h"

namespace bilancio {

// Orologio reale, basato su QDate/QDateTime. Il dominio lo riceve come Orologio.
class OrologioDiSistema final : public Orologio
{
public:
    Data oggi() const override;
    std::string istanteUtc() const override;
};

} // namespace bilancio
