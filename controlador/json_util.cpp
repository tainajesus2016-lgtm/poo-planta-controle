#include "json_util.hpp"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>

using nlohmann::json;

void exigir_json(bool condicao, const std::string& mensagem) {
    if (!condicao) {
        throw std::runtime_error(mensagem);
    }
}

const json& campo_json(const json& objeto, const char* nome) {
    if (!objeto.contains(nome)) {
        throw std::runtime_error("campo obrigatorio ausente: " +
                                 std::string(nome));
    }
    return objeto.at(nome);
}

int ler_inteiro_json(const json& valor, const std::string& campo) {
    exigir_json(valor.is_number_integer(), campo + " deve ser um inteiro");

    if (valor.is_number_unsigned()) {
        const unsigned long long numero = valor.get<unsigned long long>();
        exigir_json(
            numero <=
                static_cast<unsigned long long>(std::numeric_limits<int>::max()),
            campo + " esta fora da faixa aceita");
        return static_cast<int>(numero);
    }

    const long long numero = valor.get<long long>();
    exigir_json(
        numero >= static_cast<long long>(std::numeric_limits<int>::min()) &&
            numero <= static_cast<long long>(std::numeric_limits<int>::max()),
        campo + " esta fora da faixa aceita");
    return static_cast<int>(numero);
}

double ler_numero_json(const json& valor, const std::string& campo) {
    exigir_json(valor.is_number(), campo + " deve ser um numero");

    const double numero = valor.get<double>();
    exigir_json(std::isfinite(numero), campo + " deve ser finito");
    return numero;
}

std::string ler_texto_json(const json& valor, const std::string& campo) {
    exigir_json(valor.is_string(), campo + " deve ser um texto");
    return valor.get<std::string>();
}

std::optional<std::string> ler_texto_ou_nulo(const json& valor,
                                             const std::string& campo) {
    if (valor.is_null()) {
        return std::nullopt;
    }
    return ler_texto_json(valor, campo);
}

std::string juntar_caminho(const std::string& pasta, const std::string& nome) {
    if (pasta.empty()) {
        return nome;
    }
    return pasta + "/" + nome;
}

// Grava um JSON em um temporario e depois substitui o destino por renomeacao.
// Assim nenhum leitor ve um arquivo pela metade.
void gravar_json_atomico(const std::string& destino, const json& documento) {
    const std::string temporario = destino + ".tmp";

    {
        std::ofstream arquivo(temporario);
        if (!arquivo.is_open()) {
            throw std::runtime_error("nao foi possivel criar " + temporario);
        }

        arquivo << documento.dump(2) << '\n';
        arquivo.flush();
        if (!arquivo) {
            arquivo.close();
            std::filesystem::remove(temporario);
            throw std::runtime_error("falha ao gravar " + temporario);
        }
    }

    std::error_code erro;
    std::filesystem::rename(temporario, destino, erro);
    if (erro) {
        std::filesystem::remove(temporario);
        throw std::runtime_error("nao foi possivel substituir " + destino + ": " +
                                 erro.message());
    }
}
