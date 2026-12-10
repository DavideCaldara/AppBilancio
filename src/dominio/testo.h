#pragma once

#include <string>
#include <string_view>

namespace bilancio {

// Chiave per confrontare e cercare testi: minuscole, con le lettere accentate
// ridotte alla lettera base, così «È», «é» ed «e» sono la stessa cosa.
std::string chiaveConfronto(std::string_view testo);

} // namespace bilancio
