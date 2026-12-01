#include "dati/orologiosistema.h"

#include <QDate>
#include <QDateTime>

namespace bilancio {

Data OrologioDiSistema::oggi() const
{
    const QDate oggi = QDate::currentDate();
    return Data::crea(oggi.year(), oggi.month(), oggi.day()).value_or(Data());
}

std::string OrologioDiSistema::istanteUtc() const
{
    return QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs).toStdString();
}

} // namespace bilancio
