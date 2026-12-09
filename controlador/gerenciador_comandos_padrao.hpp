#pragma once

#include "gerenciador_comandos.hpp"

// Implementacao do contrato versao 1: id crescente, pendente reproduzido,
// expiracao em ciclos e reinicio por sessao.
class GerenciadorComandosPadrao : public GerenciadorComandos {
public:
    Resultado avaliar(EstadoControlador estado, const Aquisicao& aquisicao,
                      const std::optional<Atuadores>& decisao,
                      bool obsoleto) const override;
};
