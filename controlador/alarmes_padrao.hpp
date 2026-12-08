#pragma once

#include "regras_alarme.hpp"

#include <memory>
#include <vector>

// Catalogo padrao de alarmes, na ordem deterministica do contrato.
//
// Para criar um alarme novo: implemente RegraAlarme em um arquivo proprio e
// acrescente uma linha em criar_regras_padrao(). Nenhuma regra existente e
// alterada.
std::vector<std::unique_ptr<RegraAlarme>> criar_regras_padrao();
