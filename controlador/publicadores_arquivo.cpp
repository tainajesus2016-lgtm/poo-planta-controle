#include "publicadores_arquivo.hpp"

#include "contrato.hpp"
#include "json_util.hpp"

#include <string>
#include <vector>

#include "nlohmann/json.hpp"

using nlohmann::json;

PublicadorTelemetriaArquivo::PublicadorTelemetriaArquivo(std::string pasta)
    : pasta_(pasta) {}

void PublicadorTelemetriaArquivo::publicar(
    const Aquisicao& aquisicao, const std::vector<Alarme>& alarmes) const {
    json documento;
    documento["versao"] = aquisicao.versao;
    documento["sessao"] = aquisicao.sessao;
    documento["ciclo"] = aquisicao.ciclo;
    documento["timestamp"] = aquisicao.timestamp;

    json leituras = json::array();
    for (const Leitura& leitura : aquisicao.leituras) {
        json item;
        item["tag"] = leitura.tag;
        item["tipo"] = leitura.tipo;
        if (leitura.valor.has_value()) {
            item["valor"] = leitura.valor.value();
        } else {
            item["valor"] = nullptr;
        }
        item["unidade"] = leitura.unidade;
        item["status"] = leitura.status;
        leituras.push_back(item);
    }
    documento["leituras"] = leituras;

    json atuadores;
    atuadores["bomba"] = aquisicao.atuadores.bomba;
    atuadores["aquecedor"] = aquisicao.atuadores.aquecedor;
    documento["atuadores"] = atuadores;

    documento["ultimo_comando"] = aquisicao.ultimo_comando;

    if (aquisicao.erro_comando.has_value()) {
        documento["erro_comando"] = aquisicao.erro_comando.value();
    } else {
        documento["erro_comando"] = nullptr;
    }

    if (aquisicao.motivo_seguro.has_value()) {
        documento["motivo_seguro"] = aquisicao.motivo_seguro.value();
    } else {
        documento["motivo_seguro"] = nullptr;
    }

    json lista_alarmes = json::array();
    for (const Alarme& alarme : alarmes) {
        json item;
        item["codigo"] = alarme.codigo;
        item["mensagem"] = alarme.mensagem;
        item["severidade"] = alarme.severidade;
        lista_alarmes.push_back(item);
    }
    documento["alarmes"] = lista_alarmes;

    gravar_json_atomico(juntar_caminho(pasta_, "telemetria.json"), documento);
}

PublicadorComandoArquivo::PublicadorComandoArquivo(std::string pasta)
    : pasta_(pasta) {}

void PublicadorComandoArquivo::publicar(const Comando& comando) const {
    json documento;
    documento["versao"] = comando.versao;
    documento["sessao"] = comando.sessao;
    documento["id"] = comando.id;

    json atuadores;
    atuadores["bomba"] = comando.atuadores.bomba;
    atuadores["aquecedor"] = comando.atuadores.aquecedor;
    documento["atuadores"] = atuadores;

    gravar_json_atomico(juntar_caminho(pasta_, "comando_planta.json"),
                        documento);
}
