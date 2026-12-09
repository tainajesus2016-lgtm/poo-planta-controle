#include "registro_estrategias.hpp"

#include <map>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

// Funcao-local static: a tabela e criada na primeira chamada. Assim o
// registro de uma estrategia pode acontecer antes ou depois da inicializacao
// deste arquivo, sem ordem global fragil.
std::map<std::string, FabricaEstrategia>& tabela() {
    static std::map<std::string, FabricaEstrategia> registros;
    return registros;
}

}  // namespace

void registrar_estrategia(const std::string& nome, FabricaEstrategia fabrica) {
    if (nome.empty() || !fabrica) {
        throw std::invalid_argument(
            "nome e fabrica de estrategia sao obrigatorios");
    }
    tabela()[nome] = std::move(fabrica);
}

std::unique_ptr<Estrategia> criar_estrategia(const std::string& nome) {
    const std::map<std::string, FabricaEstrategia>& registros = tabela();
    const std::map<std::string, FabricaEstrategia>::const_iterator encontrada =
        registros.find(nome);
    if (encontrada == registros.end()) {
        throw std::invalid_argument("estrategia desconhecida: " + nome);
    }
    return encontrada->second();
}

std::vector<std::string> estrategias_disponiveis() {
    std::vector<std::string> nomes;
    for (const std::pair<const std::string, FabricaEstrategia>& par : tabela()) {
        nomes.push_back(par.first);
    }
    return nomes;
}
