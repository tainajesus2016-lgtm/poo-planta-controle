#pragma once

#include <optional>
#include <string>
#include <vector>

#include "modelo.hpp"
#include "nlohmann/json.hpp"

// Conversao dos trechos de JSON que seguem o contrato da planta.
// Fica separado da leitura para poder ser reutilizado por qualquer adaptador,
// inclusive um que receba dados de rede em vez de arquivo.

std::vector<Leitura> ler_leituras(const nlohmann::json& valor);
Atuadores ler_atuadores(const nlohmann::json& valor);
std::optional<std::string> ler_motivo_seguro(const nlohmann::json& valor);
