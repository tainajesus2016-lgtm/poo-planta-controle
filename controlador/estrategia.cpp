#include "estrategia.hpp"

#include "contrato.hpp"
#include "registro_estrategias.hpp"

#include <memory>

namespace {

// Procura uma leitura pela tag. Devolve nullptr quando a tag nao existe.
const Leitura* buscar_leitura(const Aquisicao& aquisicao,
                              const std::string& tag) {
    for (const Leitura& leitura : aquisicao.leituras) {
        if (leitura.tag == tag) {
            return &leitura;
        }
    }
    return nullptr;
}

// A decisao so pode usar leituras presentes, em operacao e com valor.
bool leitura_utilizavel(const Leitura* leitura) {
    if (leitura == nullptr) {
        return false;
    }
    if (leitura->status != "operando") {
        return false;
    }
    if (!leitura->valor.has_value()) {
        return false;
    }
    return true;
}

double limitar(double valor) {
    if (valor < contrato::atuador_min) {
        return contrato::atuador_min;
    }
    if (valor > contrato::atuador_max) {
        return contrato::atuador_max;
    }
    return valor;
}

// Erro positivo significa "abaixo do alvo": liga o atuador proporcionalmente.
double calcular_saida(double valor, double alvo, double ganho) {
    return limitar((alvo - valor) * ganho);
}

}  // namespace

std::optional<Atuadores> Histerese::decidir(const Aquisicao& aquisicao) {
    const Leitura* nivel = buscar_leitura(aquisicao, "LT-01");
    const Leitura* temperatura = buscar_leitura(aquisicao, "TT-01");

    if (!leitura_utilizavel(nivel) || !leitura_utilizavel(temperatura)) {
        return std::nullopt;
    }

    const double valor_nivel = nivel->valor.value();
    if (valor_nivel <= contrato::nivel_liga) {
        atuais_.bomba = contrato::atuador_max;
    } else if (valor_nivel >= contrato::nivel_desliga) {
        atuais_.bomba = contrato::atuador_min;
    }

    const double valor_temperatura = temperatura->valor.value();
    if (valor_temperatura <= contrato::temperatura_liga) {
        atuais_.aquecedor = contrato::atuador_max;
    } else if (valor_temperatura >= contrato::temperatura_desliga) {
        atuais_.aquecedor = contrato::atuador_min;
    }

    return atuais_;
}

std::optional<Atuadores> Proporcional::decidir(const Aquisicao& aquisicao) {
    const Leitura* nivel = buscar_leitura(aquisicao, "LT-01");
    const Leitura* temperatura = buscar_leitura(aquisicao, "TT-01");

    if (!leitura_utilizavel(nivel) || !leitura_utilizavel(temperatura)) {
        return std::nullopt;
    }

    Atuadores atuadores;
    atuadores.bomba = calcular_saida(nivel->valor.value(),
                                     contrato::nivel_alvo,
                                     contrato::ganho_nivel);
    atuadores.aquecedor = calcular_saida(temperatura->valor.value(),
                                         contrato::temperatura_alvo,
                                         contrato::ganho_temperatura);
    return atuadores;
}

// Registro das politicas padrao. Os objetos abaixo existem apenas pelo efeito
// do construtor: cadastrar cada nome no registro de estrategias.
//
// Uma politica nova segue o mesmo formato em um arquivo proprio. Nenhuma
// linha deste arquivo precisa ser alterada.
namespace {

struct RegistroHisterese {
    RegistroHisterese() {
        registrar_estrategia("histerese", []() {
            return std::unique_ptr<Estrategia>(new Histerese());
        });
    }
};

struct RegistroProporcional {
    RegistroProporcional() {
        registrar_estrategia("proporcional", []() {
            return std::unique_ptr<Estrategia>(new Proporcional());
        });
    }
};

[[maybe_unused]] const RegistroHisterese registro_histerese;
[[maybe_unused]] const RegistroProporcional registro_proporcional;

}  // namespace
