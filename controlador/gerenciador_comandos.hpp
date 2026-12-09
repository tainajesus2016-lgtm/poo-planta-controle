#pragma once

#include <optional>

#include "modelo.hpp"

// Porta das regras de reconciliacao entre a planta e o controlador:
// sessao, ciclo processado, id confirmado, id pendente e expiracao.
//
// O Controlador nao conhece a implementacao padrao. Assim, um protocolo
// diferente (outra politica de ids, outro armazenamento) entra como nova
// classe, sem alterar a orquestracao.
class GerenciadorComandos {
public:
    struct Resultado {
        EstadoControlador estado;
        std::optional<Comando> comando;
    };

    virtual ~GerenciadorComandos() = default;

    virtual Resultado avaliar(EstadoControlador estado,
                              const Aquisicao& aquisicao,
                              const std::optional<Atuadores>& decisao,
                              bool obsoleto) const = 0;
};
