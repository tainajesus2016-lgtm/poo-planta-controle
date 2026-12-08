#include "estrategia_proporcional.hpp"

#include "contrato.hpp"
#include "registro_estrategias.hpp"

#include <memory>

namespace {

const Leitura* buscar_leitura(const Aquisicao& aquisicao,
                              const std::string& tag) {
    for (const Leitura& leitura : aquisicao.leituras) {
        if (leitura.tag == tag) {
            return &leitura;
        }
    }
    return nullptr;
}

bool leitura_utilizavel(const Leitura* leitura) {
    if (leitura == nullptr) {
        return false;
    }
    if (leitura->status != "operando") {
        return false;
    }
    return leitura->valor.has_value();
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

namespace {

struct RegistroProporcional {
    RegistroProporcional() {
        registrar_estrategia("proporcional", []() {
            return std::unique_ptr<Estrategia>(new Proporcional());
        });
    }
};

[[maybe_unused]] const RegistroProporcional registro_proporcional;

}  // namespace
