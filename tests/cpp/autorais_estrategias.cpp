#include "contrato.hpp"
#include "estrategia.hpp"
#include "estrategia_proporcional.hpp"
#include "registro_estrategias.hpp"

#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

void verificar(bool condicao, const char* mensagem) {
    if (!condicao) {
        throw std::runtime_error(mensagem);
    }
}

Leitura criar_leitura(const std::string& tag, const std::string& tipo,
                      double valor, const std::string& unidade) {
    Leitura leitura;
    leitura.tag = tag;
    leitura.tipo = tipo;
    leitura.valor = valor;
    leitura.unidade = unidade;
    leitura.status = "operando";
    return leitura;
}

Aquisicao criar_aquisicao(double nivel, double temperatura) {
    Aquisicao aquisicao;
    aquisicao.versao = contrato::versao;
    aquisicao.sessao = "sessao-proporcional";
    aquisicao.ciclo = 1;
    aquisicao.timestamp = "2999-01-01T00:00:00Z";
    aquisicao.leituras.push_back(criar_leitura("LT-01", "nivel", nivel, "%"));
    aquisicao.leituras.push_back(
        criar_leitura("TT-01", "temperatura", temperatura, "C"));
    return aquisicao;
}

void verificar_decisao(const std::optional<Atuadores>& decisao, double bomba,
                       double aquecedor, const char* mensagem) {
    verificar(decisao.has_value(), mensagem);
    verificar(decisao.value().bomba == bomba, mensagem);
    verificar(decisao.value().aquecedor == aquecedor, mensagem);
}

void testar_proporcional() {
    Proporcional proporcional;

    // Erro grande: a saida satura em 100%.
    verificar_decisao(proporcional.decidir(criar_aquisicao(40.0, 20.0)), 100.0,
                      100.0, "erro grande deveria saturar os atuadores");

    // Erro intermediario: a saida e proporcional, nao apenas liga/desliga.
    verificar_decisao(proporcional.decidir(criar_aquisicao(45.0, 25.0)), 50.0,
                      20.0, "a saida deveria ser proporcional ao erro");

    // No alvo, os atuadores ficam desligados.
    verificar_decisao(proporcional.decidir(criar_aquisicao(50.0, 26.0)), 0.0,
                      0.0, "no alvo os atuadores deveriam ficar em zero");

    // Acima do alvo nao ha atuacao negativa.
    verificar_decisao(proporcional.decidir(criar_aquisicao(60.0, 30.0)), 0.0,
                      0.0, "acima do alvo a saida nao pode ficar negativa");

    Aquisicao sem_temperatura = criar_aquisicao(40.0, 20.0);
    sem_temperatura.leituras.resize(1);
    verificar(!proporcional.decidir(sem_temperatura).has_value(),
              "leitura ausente deveria impedir a decisao proporcional");

    Aquisicao com_falha = criar_aquisicao(40.0, 20.0);
    com_falha.leituras[0].status = "falha";
    com_falha.leituras[0].valor = std::nullopt;
    verificar(!proporcional.decidir(com_falha).has_value(),
              "leitura em falha deveria impedir a decisao proporcional");
}

void testar_registro() {
    const std::vector<std::string> nomes = estrategias_disponiveis();
    bool achou_histerese = false;
    bool achou_proporcional = false;
    for (const std::string& nome : nomes) {
        achou_histerese = achou_histerese || nome == "histerese";
        achou_proporcional = achou_proporcional || nome == "proporcional";
    }
    verificar(achou_histerese, "histerese deveria continuar registrada");
    verificar(achou_proporcional, "proporcional deveria estar registrada");

    const std::unique_ptr<Estrategia> criada =
        criar_estrategia("proporcional");
    verificar(criada != nullptr, "o registro deveria criar proporcional");
    verificar_decisao(criada->decidir(criar_aquisicao(45.0, 25.0)), 50.0,
                      20.0, "a fabrica deveria devolver a politica correta");
}

int main() {
    try {
        testar_proporcional();
        testar_registro();
        std::cout << "OK: estrategia proporcional e registro de politicas\n";
        return 0;
    } catch (const std::exception& erro) {
        std::cerr << "FALHOU: " << erro.what() << '\n';
        return 1;
    }
}
