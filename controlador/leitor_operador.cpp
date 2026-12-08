#include "leitor_operador.hpp"

#include "contrato.hpp"
#include "json_util.hpp"
#include "validacao.hpp"

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

#include "nlohmann/json.hpp"

using nlohmann::json;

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
