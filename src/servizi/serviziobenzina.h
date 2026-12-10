#pragma once

#include "dominio/benzina.h"
#include "dominio/orologio.h"
#include "dominio/repository.h"

#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace bilancio {

struct RegistroBenzina
{
    std::vector<RigaRegistro> righe;   // nell'ordine del contachilometri
    RiepilogoBenzina riepilogo;
};

// Registro benzina (sezione 8): rifornimenti con km e importo, collegati se
// possibile al movimento di carburante.
class ServizioBenzina
{
public:
    ServizioBenzina(Archivio &archivio, const Orologio &orologio) : m_archivio(archivio), m_orologio(orologio) {}

    Data oggi() const { return m_orologio.oggi(); }

    RegistroBenzina registro();
    // Spesa nei rifornimenti dei mesi che terminano con ultimo, dal più vecchio.
    std::vector<std::pair<Mese, Denaro>> spesaMensile(Mese ultimo, int mesi);

    std::optional<Rifornimento> perMovimento(Id movimentoId);
    // Controlli senza salvare (km coerenti con gli altri rifornimenti).
    std::vector<std::string> verifica(const Rifornimento &rifornimento);
    // Inserisce o aggiorna; restituisce gli errori (vuoto = salvato).
    std::vector<std::string> salva(Rifornimento &rifornimento);
    void elimina(Id id);

    // Salva il movimento di carburante e il suo rifornimento in un'unica transazione:
    // o si salva tutto o niente. Con rifornimento vuoto e rifornimentoDaEliminare valorizzato
    // si toglie il collegamento. Restituisce gli errori di validazione (vuoto = salvato);
    // un errore del database solleva ErroreDati e annulla tutto.
    std::vector<std::string> salvaMovimento(Movimento &movimento, std::optional<Rifornimento> &rifornimento,
                                            std::optional<Id> rifornimentoDaEliminare);

    // Km attuali dell'auto, dalle letture e dai rifornimenti.
    std::optional<Contachilometri> contachilometri();
    // Registra i km letti oggi; una lettura già fatta oggi viene corretta.
    // Restituisce gli errori (vuoto = salvato).
    std::vector<std::string> aggiornaContachilometri(std::int64_t km);

    // Vero se la categoria è quella del carburante: registrata come tale (resta
    // riconosciuta anche se rinominata), con l'icona della pompa o il nome «Carburante».
    bool categoriaCarburante(Id categoriaId);

private:
    Archivio &m_archivio;
    const Orologio &m_orologio;
};

} // namespace bilancio
