#pragma once

#include <optional>
#include <string>

#include "portas.hpp"

// Adaptadores de entrada em arquivo.
//
// Os dois leitores compartilham o mesmo modulo porque ambos convertem um
// documento JSON local em um tipo do dominio. Cada um continua implementando
// uma porta diferente e mantendo uma responsabilidade propria.

// Le e valida planta.json.
class LeitorPlanta : public FonteAquisicao {
public:
    LeitorPlanta(std::string pasta);

    Aquisicao ler() const override;

private:
    std::string pasta_;
};

// Le operador_comando.json, escrito pelo supervisor.
//
// Arquivo ausente significa "sem pedido": o controlador segue a politica
// automatica. Arquivo presente e invalido nao vira comando; o Controlador
// registra o aviso e tambem segue no automatico.
class LeitorOperador : public FonteSolicitacaoOperador {
public:
    LeitorOperador(std::string pasta);

    std::optional<SolicitacaoOperador> ler() const override;

private:
    std::string pasta_;
};
