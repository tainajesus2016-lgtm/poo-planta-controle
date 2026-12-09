#include "leitores_arquivo.hpp"

#include "contrato.hpp"
#include "json_util.hpp"
#include "tempo.hpp"
#include "validacao.hpp"

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

#include "nlohmann/json.hpp"

using nlohmann::json;

LeitorPlanta::LeitorPlanta(std::string pasta)
    : pasta_(pasta) {}

Aquisicao LeitorPlanta::ler() const {
    const std::string nome = juntar_caminho(pasta_, "planta.json");

    std::ifstream arquivo(nome);
    if (!arquivo.is_open()) {
        throw std::runtime_error("nao foi possivel abrir " + nome);
    }

    json documento;
    try {
        arquivo >> documento;
    } catch (const json::exception& erro) {
        throw std::runtime_error("JSON invalido em " + nome + ": " +
                                 erro.what());
    }

    exigir_json(documento.is_object(),
                nome + " deve conter um objeto JSON");
    exigir_json(!documento.empty(), nome + " nao pode ser um objeto vazio");

    Aquisicao aquisicao;
    aquisicao.versao =
        ler_inteiro_json(campo_json(documento, "versao"), "versao");
    exigir_json(aquisicao.versao == contrato::versao, "versao deve ser 1");

    aquisicao.sessao =
        ler_texto_json(campo_json(documento, "sessao"), "sessao");
    exigir_json(!aquisicao.sessao.empty(), "sessao nao pode ser vazia");

    aquisicao.ciclo =
        ler_inteiro_json(campo_json(documento, "ciclo"), "ciclo");
    exigir_json(aquisicao.ciclo > 0, "ciclo deve ser positivo");

    aquisicao.timestamp =
        ler_texto_json(campo_json(documento, "timestamp"), "timestamp");
    validar_timestamp(aquisicao.timestamp);

    aquisicao.leituras = ler_leituras(campo_json(documento, "leituras"));
    aquisicao.atuadores = ler_atuadores(campo_json(documento, "atuadores"));

    aquisicao.ultimo_comando = ler_inteiro_json(
        campo_json(documento, "ultimo_comando"), "ultimo_comando");
    exigir_json(aquisicao.ultimo_comando >= 0,
                "ultimo_comando nao pode ser negativo");

    aquisicao.erro_comando = ler_texto_ou_nulo(
        campo_json(documento, "erro_comando"), "erro_comando");
    aquisicao.motivo_seguro =
        ler_motivo_seguro(campo_json(documento, "motivo_seguro"));

    return aquisicao;
}

LeitorOperador::LeitorOperador(std::string pasta)
    : pasta_(pasta) {}

std::optional<SolicitacaoOperador> LeitorOperador::ler() const {
    const std::string nome = juntar_caminho(pasta_, "operador_comando.json");

    // O supervisor publica este arquivo apenas quando o operador intervem.
    if (!std::filesystem::exists(nome)) {
        return std::nullopt;
    }

    std::ifstream arquivo(nome);
    if (!arquivo.is_open()) {
        throw std::runtime_error("nao foi possivel abrir " + nome);
    }

    json documento;
    try {
        arquivo >> documento;
    } catch (const json::exception& erro) {
        throw std::runtime_error("JSON invalido em " + nome + ": " +
                                 erro.what());
    }

    exigir_json(documento.is_object() && !documento.empty(),
                nome + " deve conter um objeto JSON nao vazio");

    const int versao =
        ler_inteiro_json(campo_json(documento, "versao"), "versao");
    exigir_json(versao == contrato::versao, "versao deve ser 1");

    const std::string modo =
        ler_texto_json(campo_json(documento, "modo"), "modo");
    exigir_json(modo == "manual" || modo == "automatico",
                "modo deve ser manual ou automatico");

    SolicitacaoOperador solicitacao;
    solicitacao.manual = modo == "manual";
    solicitacao.atuadores =
        ler_atuadores(campo_json(documento, "atuadores"));
    return solicitacao;
}
