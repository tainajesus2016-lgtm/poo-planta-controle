#pragma once

#include "estrategia.hpp"

// Segunda politica real do projeto: controle proporcional ao erro.
//
// Diferente da histerese, a potencia nao fica restrita a 0 ou 100: quanto mais
// longe do alvo, maior a saida. O resultado e limitado a faixa dos atuadores.
// A classe nao guarda estado entre ciclos, portanto recusar uma leitura nao
// altera a proxima decisao.
class Proporcional : public Estrategia {
public:
    std::optional<Atuadores> decidir(const Aquisicao& aquisicao) override;
};
