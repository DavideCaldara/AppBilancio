#include "viewmodel/preferenze.h"

#include <QDir>
#include <QStandardPaths>

namespace bilancio::preferenze {

QString percorso()
{
    const QString cartella = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return QDir(cartella).filePath(QStringLiteral("impostazioni.ini"));
}

QSettings apri()
{
    return QSettings(percorso(), QSettings::IniFormat);
}

} // namespace bilancio::preferenze
