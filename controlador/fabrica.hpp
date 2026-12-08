#pragma once

#include <string>
#include <vector>

#include "dependencias.hpp"

// Composition root: o unico lugar que conhece as classes concretas.
//
// O nucleo (Controlador) so ve as portas de Dependencias. Trocar um adaptador
// ou uma politica significa mudar esta montagem, nao o nucleo.
Dependencias dependencias_padrao(const std::string& pasta,
                                 const std::string& estrategia);
