#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "estrategia.hpp"

// Registro de politicas de controle.
//
// Cada politica se registra pelo nome na inicializacao do proprio arquivo.
// Para acrescentar uma politica, crie um .cpp que implemente Estrategia e
// chame registrar_estrategia() no final. main, Controlador e fabrica ficam
// intactos.

using FabricaEstrategia = std::function<std::unique_ptr<Estrategia>()>;

void registrar_estrategia(const std::string& nome, FabricaEstrategia fabrica);

// Lanca std::invalid_argument quando o nome nao estiver registrado.
std::unique_ptr<Estrategia> criar_estrategia(const std::string& nome);

// Nomes em ordem alfabetica, para ajuda e diagnostico.
std::vector<std::string> estrategias_disponiveis();
