#pragma once

#include <memory>

#include "estrategia.hpp"
#include "gerenciador_comandos.hpp"
#include "portas.hpp"
#include "regras_alarme.hpp"

// Tudo que o Controlador precisa, sempre como abstracao.
//
// A montagem concreta fica na fabrica. Assim o nucleo nao inclui nenhum
// adaptador de arquivo e pode ser testado com objetos em memoria.
struct Dependencias {
    std::unique_ptr<FonteAquisicao> aquisicao;
    std::unique_ptr<PublicadorTelemetria> telemetria;
    std::unique_ptr<PublicadorComando> comando;
    std::unique_ptr<RepositorioEstado> estado;
    std::unique_ptr<Estrategia> estrategia;
    std::unique_ptr<GerenciadorComandos> comandos;
    std::unique_ptr<AvaliadorAlarmes> alarmes;
    std::unique_ptr<Relogio> relogio;

    // Opcional: quando nulo, o controlador opera somente no modo automatico.
    // Testes antigos que montam Dependencias em memoria continuam validos.
    std::unique_ptr<FonteSolicitacaoOperador> operador;
};
