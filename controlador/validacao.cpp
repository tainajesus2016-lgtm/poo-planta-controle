#include "validacao.hpp"

#include "contrato.hpp"
#include "json_util.hpp"

#include <string>
#include <vector>

using nlohmann::json;

std::vector<Leitura> ler_leituras(const json& valor) {
    exigir_json(valor.is_array() && !valor.empty(),
                "leituras deve ser uma lista nao vazia");

    std::vector<Leitura> leituras;
    std::vector<std::string> tags;

    for (const json& item : valor) {
        exigir_json(item.is_object(), "cada leitura deve ser um objeto");

        Leitura leitura;
        leitura.tag = ler_texto_json(campo_json(item, "tag"), "tag da leitura");
        exigir_json(!leitura.tag.empty(), "tag da leitura nao pode ser vazia");

        for (const std::string& tag : tags) {
            exigir_json(tag != leitura.tag,
                        "tag repetida em leituras: " + leitura.tag);
        }
        tags.push_back(leitura.tag);

        leitura.tipo =
            ler_texto_json(campo_json(item, "tipo"), "tipo da leitura");
        exigir_json(leitura.tipo == "nivel" || leitura.tipo == "temperatura",
                    "tipo da leitura desconhecido: " + leitura.tipo);

        leitura.unidade =
            ler_texto_json(campo_json(item, "unidade"), "unidade da leitura");
        const std::string unidade_esperada =
            leitura.tipo == "nivel" ? "%" : "C";
        exigir_json(leitura.unidade == unidade_esperada,
                    "unidade incompativel com o tipo da leitura " + leitura.tag);

        leitura.status =
            ler_texto_json(campo_json(item, "status"), "status da leitura");
        exigir_json(leitura.status == "operando" || leitura.status == "falha",
                    "status da leitura desconhecido: " + leitura.status);

        const json& valor_lido = campo_json(item, "valor");
        if (valor_lido.is_null()) {
            exigir_json(leitura.status == "falha",
                        "valor null so e permitido quando status for falha");
            leitura.valor = std::nullopt;
        } else {
            const double numero =
                ler_numero_json(valor_lido, "valor da leitura");
            exigir_json(numero >= contrato::leitura_min &&
                            numero <= contrato::leitura_max,
                        "valor da leitura deve estar entre 0 e 100");
            leitura.valor = numero;
        }

        leituras.push_back(leitura);
    }

    return leituras;
}

Atuadores ler_atuadores(const json& valor) {
    exigir_json(valor.is_object(), "atuadores deve ser um objeto");
    exigir_json(valor.size() == 2 && valor.contains("bomba") &&
                    valor.contains("aquecedor"),
                "atuadores deve conter exatamente bomba e aquecedor");

    Atuadores atuadores;
    atuadores.bomba =
        ler_numero_json(campo_json(valor, "bomba"), "atuador bomba");
    atuadores.aquecedor =
        ler_numero_json(campo_json(valor, "aquecedor"), "atuador aquecedor");

    exigir_json(atuadores.bomba >= contrato::atuador_min &&
                    atuadores.bomba <= contrato::atuador_max,
                "atuador bomba deve estar entre 0 e 100");
    exigir_json(atuadores.aquecedor >= contrato::atuador_min &&
                    atuadores.aquecedor <= contrato::atuador_max,
                "atuador aquecedor deve estar entre 0 e 100");

    return atuadores;
}

std::optional<std::string> ler_motivo_seguro(const json& valor) {
    const std::optional<std::string> motivo =
        ler_texto_ou_nulo(valor, "motivo_seguro");
    if (!motivo.has_value()) {
        return std::nullopt;
    }

    const std::string texto = motivo.value();
    exigir_json(texto == "sem_arquivo" || texto == "comando_invalido" ||
                    texto == "comando_expirado" || texto == "sem_comando",
                "motivo_seguro tem valor desconhecido: " + texto);
    return motivo;
}
