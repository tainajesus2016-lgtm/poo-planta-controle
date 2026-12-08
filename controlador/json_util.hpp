#pragma once

#include <optional>
#include <string>

#include "nlohmann/json.hpp"

// Utilitarios de JSON usados pelos adaptadores de arquivo.
// Nao conhecem o contrato da planta: apenas acessam campos e gravam de forma
// segura.

void exigir_json(bool condicao, const std::string& mensagem);

const nlohmann::json& campo_json(const nlohmann::json& objeto,
                                 const char* nome);

int ler_inteiro_json(const nlohmann::json& valor, const std::string& campo);
double ler_numero_json(const nlohmann::json& valor, const std::string& campo);
std::string ler_texto_json(const nlohmann::json& valor,
                           const std::string& campo);
std::optional<std::string> ler_texto_ou_nulo(const nlohmann::json& valor,
                                             const std::string& campo);

// Junta a pasta com o nome do arquivo. Pasta vazia devolve o nome.
std::string juntar_caminho(const std::string& pasta, const std::string& nome);

// Grava em arquivo temporario no mesmo diretorio e substitui por renomeacao.
void gravar_json_atomico(const std::string& destino,
                         const nlohmann::json& documento);
