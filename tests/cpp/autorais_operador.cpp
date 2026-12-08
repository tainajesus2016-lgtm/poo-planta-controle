#include "contrato.hpp"
#include "controlador.hpp"
#include "leitores_arquivo.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>

#include "nlohmann/json.hpp"

using nlohmann::json;

void verificar(bool condicao, const char* mensagem) {
    if (!condicao) {
        throw std::runtime_error(mensagem);
    }
}

void gravar_texto(const std::filesystem::path& caminho,
                  const std::string& conteudo) {
    std::ofstream arquivo(caminho);
    if (!arquivo.is_open()) {
        throw std::runtime_error("nao foi possivel criar " + caminho.string());
    }
    arquivo << conteudo;
}

void gravar_json(const std::filesystem::path& caminho, const json& documento) {
    gravar_texto(caminho, documento.dump(2) + "\n");
}

json ler_json(const std::filesystem::path& caminho) {
    std::ifstream arquivo(caminho);
    if (!arquivo.is_open()) {
        throw std::runtime_error("nao foi possivel abrir " + caminho.string());
    }
    json documento;
    arquivo >> documento;
    return documento;
}

json solicitacao_json(const std::string& modo, double bomba,
                      double aquecedor) {
    json documento;
    documento["versao"] = contrato::versao;
    documento["modo"] = modo;
    documento["atuadores"]["bomba"] = bomba;
    documento["atuadores"]["aquecedor"] = aquecedor;
    return documento;
}

json planta_json(const std::string& sessao, int ciclo, int ultimo_comando,
                 double nivel, double temperatura) {
    json documento;
    documento["versao"] = contrato::versao;
    documento["sessao"] = sessao;
    documento["ciclo"] = ciclo;
    documento["timestamp"] = "2999-01-01T00:00:00Z";
    documento["leituras"] = json::array();
    documento["leituras"].push_back(
        {{"tag", "LT-01"},
         {"tipo", "nivel"},
         {"valor", nivel},
         {"unidade", "%"},
         {"status", "operando"}});
    documento["leituras"].push_back(
        {{"tag", "TT-01"},
         {"tipo", "temperatura"},
         {"valor", temperatura},
         {"unidade", "C"},
         {"status", "operando"}});
    documento["atuadores"]["bomba"] = 0.0;
    documento["atuadores"]["aquecedor"] = 0.0;
    documento["ultimo_comando"] = ultimo_comando;
    documento["erro_comando"] = nullptr;
    documento["motivo_seguro"] = nullptr;
    return documento;
}

void testar_leitor(const std::filesystem::path& pasta) {
    LeitorOperador leitor(pasta.string());

    // Sem arquivo, o controlador continua no automatico.
    verificar(!leitor.ler().has_value(),
              "arquivo ausente deveria significar sem pedido");

    gravar_json(pasta / "operador_comando.json",
                solicitacao_json("manual", 33.0, 44.0));
    const std::optional<SolicitacaoOperador> manual = leitor.ler();
    verificar(manual.has_value(), "pedido manual deveria ser lido");
    verificar(manual.value().manual, "modo manual deveria ser reconhecido");
    verificar(manual.value().atuadores.bomba == 33.0 &&
                  manual.value().atuadores.aquecedor == 44.0,
              "leitor deveria preservar os atuadores pedidos");

    gravar_json(pasta / "operador_comando.json",
                solicitacao_json("automatico", 0.0, 0.0));
    const std::optional<SolicitacaoOperador> automatico = leitor.ler();
    verificar(automatico.has_value() && !automatico.value().manual,
              "modo automatico deveria ser reconhecido");

    gravar_json(pasta / "operador_comando.json",
                solicitacao_json("manual", 101.0, 0.0));
    bool recusou = false;
    try {
        leitor.ler();
    } catch (const std::exception&) {
        recusou = true;
    }
    verificar(recusou, "atuador fora da faixa deveria ser recusado");

    gravar_texto(pasta / "operador_comando.json", "{");
    recusou = false;
    try {
        leitor.ler();
    } catch (const std::exception&) {
        recusou = true;
    }
    verificar(recusou, "JSON invalido do operador deveria ser recusado");
}

void testar_controlador(const std::filesystem::path& pasta) {
    gravar_json(pasta / "planta.json",
                planta_json("sessao-operador", 1, 0, 50.0, 26.0));
    gravar_json(pasta / "operador_comando.json",
                solicitacao_json("manual", 33.0, 44.0));

    Controlador controlador(pasta.string());
    verificar(controlador.executar(true, 1.0, 10.0) == 0,
              "pedido manual deveria ser processado");
    const json manual = ler_json(pasta / "comando_planta.json");
    verificar(manual.at("id").get<int>() == 1,
              "pedido manual deveria usar o id esperado");
    verificar(manual.at("atuadores").at("bomba").get<double>() == 33.0 &&
                  manual.at("atuadores").at("aquecedor").get<double>() == 44.0,
              "pedido manual deveria prevalecer sobre a histerese");

    // No ciclo seguinte o operador devolve o controle a politica automatica.
    gravar_json(pasta / "planta.json",
                planta_json("sessao-operador", 2, 1, 50.0, 26.0));
    gravar_json(pasta / "operador_comando.json",
                solicitacao_json("automatico", 33.0, 44.0));
    verificar(controlador.executar(true, 1.0, 10.0) == 0,
              "retorno ao automatico deveria ser processado");
    const json automatico = ler_json(pasta / "comando_planta.json");
    verificar(automatico.at("id").get<int>() == 2,
              "retorno ao automatico deveria emitir o proximo id");
    verificar(automatico.at("atuadores").at("bomba").get<double>() == 0.0 &&
                  automatico.at("atuadores").at("aquecedor").get<double>() == 0.0,
              "histerese no alvo deveria desligar os atuadores");

    // Pedido invalido nao pode derrubar o controle: segue no automatico.
    gravar_json(pasta / "planta.json",
                planta_json("sessao-operador", 3, 2, 50.0, 26.0));
    gravar_texto(pasta / "operador_comando.json", "{");
    verificar(controlador.executar(true, 1.0, 10.0) == 0,
              "pedido invalido nao deveria derrubar o controlador");
    const json apos_invalido = ler_json(pasta / "comando_planta.json");
    verificar(apos_invalido.at("id").get<int>() == 3,
              "pedido invalido deveria manter a politica automatica");
}

int main() {
    const long long identificador =
        std::chrono::system_clock::now().time_since_epoch().count();
    const std::filesystem::path raiz =
        std::filesystem::temp_directory_path() /
        ("autorais_operador_" + std::to_string(identificador));

    try {
        std::filesystem::remove_all(raiz);
        const std::filesystem::path leitura = raiz / "leitura";
        const std::filesystem::path controle = raiz / "controle";
        std::filesystem::create_directories(leitura);
        std::filesystem::create_directories(controle);

        testar_leitor(leitura);
        testar_controlador(controle);

        std::filesystem::remove_all(raiz);
        std::cout << "OK: pedido do operador, modo manual e fallback automatico\n";
        return 0;
    } catch (const std::exception& erro) {
        std::filesystem::remove_all(raiz);
        std::cerr << "FALHOU: " << erro.what() << '\n';
        return 1;
    }
}
