#include "repositorio_estado_arquivo.hpp"

#include "contrato.hpp"
#include "json_util.hpp"
#include "validacao.hpp"

#include <fstream>
#include <stdexcept>
#include <string>

#include "nlohmann/json.hpp"

using nlohmann::json;

RepositorioEstadoArquivo::RepositorioEstadoArquivo(std::string pasta)
    : pasta_(pasta) {}

EstadoControlador RepositorioEstadoArquivo::carregar() const {
    const std::string nome = juntar_caminho(pasta_, "controlador_estado.json");

    std::ifstream arquivo(nome);
    if (!arquivo.is_open()) {
        return EstadoControlador();
    }

    try {
        json documento;
        arquivo >> documento;

        exigir_json(documento.is_object() && !documento.empty(),
                    nome + " deve conter um objeto JSON");

        EstadoControlador estado;
        estado.versao =
            ler_inteiro_json(campo_json(documento, "versao"), "versao do estado");
        exigir_json(estado.versao == contrato::versao,
                    "versao do estado deve ser 1");

        estado.sessao =
            ler_texto_json(campo_json(documento, "sessao"), "sessao do estado");
        exigir_json(!estado.sessao.empty(),
                    "sessao do estado nao pode ser vazia");

        estado.ultimo_ciclo_processado = ler_inteiro_json(
            campo_json(documento, "ultimo_ciclo_processado"),
            "ultimo_ciclo_processado");
        exigir_json(estado.ultimo_ciclo_processado >= 0,
                    "ultimo_ciclo_processado nao pode ser negativo");

        estado.ultimo_id_confirmado = ler_inteiro_json(
            campo_json(documento, "ultimo_id_confirmado"),
            "ultimo_id_confirmado");
        exigir_json(estado.ultimo_id_confirmado >= 0,
                    "ultimo_id_confirmado nao pode ser negativo");

        const json& id_pendente = campo_json(documento, "id_pendente");
        if (!id_pendente.is_null()) {
            estado.id_pendente =
                ler_inteiro_json(id_pendente, "id_pendente do estado");
        }

        estado.ciclo_emissao =
            ler_inteiro_json(campo_json(documento, "ciclo_emissao"),
                             "ciclo_emissao");
        exigir_json(estado.ciclo_emissao >= 0,
                    "ciclo_emissao nao pode ser negativo");

        const json& atuadores = campo_json(documento, "atuadores_pendentes");
        if (!atuadores.is_null()) {
            estado.atuadores_pendentes = ler_atuadores(atuadores);
        }

        if (estado.id_pendente.has_value()) {
            exigir_json(estado.id_pendente.value() > 0,
                        "id_pendente deve ser positivo");
            exigir_json(estado.atuadores_pendentes.has_value(),
                        "id_pendente exige atuadores_pendentes");
            exigir_json(estado.ciclo_emissao > 0,
                        "id_pendente exige ciclo_emissao positivo");
        } else {
            exigir_json(!estado.atuadores_pendentes.has_value(),
                        "atuadores_pendentes exige id_pendente");
            exigir_json(estado.ciclo_emissao == 0,
                        "sem id_pendente, ciclo_emissao deve ser 0");
        }

        return estado;
    } catch (const std::exception&) {
        // Estado ausente, ilegivel ou corrompido: primeira execucao.
        return EstadoControlador();
    }
}

void RepositorioEstadoArquivo::salvar(const EstadoControlador& estado) const {
    json documento;
    documento["versao"] = estado.versao;
    documento["sessao"] = estado.sessao;
    documento["ultimo_ciclo_processado"] = estado.ultimo_ciclo_processado;
    documento["ultimo_id_confirmado"] = estado.ultimo_id_confirmado;

    if (estado.id_pendente.has_value()) {
        documento["id_pendente"] = estado.id_pendente.value();
    } else {
        documento["id_pendente"] = nullptr;
    }

    documento["ciclo_emissao"] = estado.ciclo_emissao;

    if (estado.atuadores_pendentes.has_value()) {
        json atuadores;
        atuadores["bomba"] = estado.atuadores_pendentes.value().bomba;
        atuadores["aquecedor"] = estado.atuadores_pendentes.value().aquecedor;
        documento["atuadores_pendentes"] = atuadores;
    } else {
        documento["atuadores_pendentes"] = nullptr;
    }

    gravar_json_atomico(juntar_caminho(pasta_, "controlador_estado.json"),
                        documento);
}
