#include "regras_alarme.hpp"

#include <optional>
#include <utility>
#include <vector>

// O construtor recebe a lista por valor e transfere a posse para o membro.
// std::move e necessario aqui porque a lista contem std::unique_ptr.
AvaliadorSequencial::AvaliadorSequencial(
    std::vector<std::unique_ptr<RegraAlarme>> regras)
    : regras_(std::move(regras)) {}

std::vector<Alarme> AvaliadorSequencial::avaliar(const Aquisicao& aquisicao,
                                                 double obsolescencia,
                                                 long long agora) const {
    std::vector<Alarme> alarmes;
    for (const std::unique_ptr<RegraAlarme>& regra : regras_) {
        const std::optional<Alarme> alarme =
            regra->avaliar(aquisicao, obsolescencia, agora);
        if (alarme.has_value()) {
            alarmes.push_back(alarme.value());
        }
    }
    return alarmes;
}
