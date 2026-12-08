#pragma once

#include <string>

#include "portas.hpp"

// Adaptador de entrada: le operador_comando.json, escrito pelo supervisor.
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
