#pragma once

#include <QSettings>
#include <QString>

namespace bilancio::preferenze {

// Preferenze dell'interfaccia (tema, interruttori ricordati) in un file
// accanto al database, nella cartella privata dell'app.
QString percorso();
QSettings apri();

} // namespace bilancio::preferenze
