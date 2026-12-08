#pragma once

#include "modelo.hpp"

#include <optional>
#include <vector>

// Portas do nucleo: contratos pequenos que o Controlador conhece.
//
// Uma "porta" e uma interface. O nucleo depende destas interfaces; os
// adaptadores (arquivo, memoria, TCP, banco) ficam do lado de fora.
// Para acrescentar uma origem, um destino ou um relogio diferente, basta
// implementar a porta correspondente e ligar na fabrica. Nenhuma classe
// existente precisa ser alterada.

// De onde vem a aquisicao (planta.json, memoria, rede...).
class FonteAquisicao {
public:
    virtual ~FonteAquisicao() = default;
    virtual Aquisicao ler() const = 0;
};

// Para onde vai a telemetria validada.
class PublicadorTelemetria {
public:
    virtual ~PublicadorTelemetria() = default;
    virtual void publicar(const Aquisicao& aquisicao,
                          const std::vector<Alarme>& alarmes) const = 0;
};

// Para onde vai a solicitacao de atuacao.
class PublicadorComando {
public:
    virtual ~PublicadorComando() = default;
    virtual void publicar(const Comando& comando) const = 0;
};

// Onde o controlador guarda o que ja fez entre execucoes.
class RepositorioEstado {
public:
    virtual ~RepositorioEstado() = default;
    virtual EstadoControlador carregar() const = 0;
    virtual void salvar(const EstadoControlador& estado) const = 0;
};

// Fonte de tempo. Separar permite testar obsolescencia com um relogio fixo.
class Relogio {
public:
    virtual ~Relogio() = default;
    virtual long long agora_em_segundos() const = 0;
};

// Pedido opcional do operador. O supervisor grava o arquivo; o controlador
// decide se ele pode substituir a politica automatica naquele ciclo.
struct SolicitacaoOperador {
    bool manual = false;
    Atuadores atuadores;
};

// De onde vem a vontade do operador (arquivo proprio, memoria, rede...).
// Ausencia de pedido significa "continue no modo automatico".
class FonteSolicitacaoOperador {
public:
    virtual ~FonteSolicitacaoOperador() = default;
    virtual std::optional<SolicitacaoOperador> ler() const = 0;
};
