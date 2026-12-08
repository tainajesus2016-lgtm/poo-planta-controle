#pragma once

#include "modelo.hpp"

#include <optional>

// Padrao Strategy: a aquisicao nao precisa saber qual politica esta sendo usada.
// Para trocar a politica, basta criar outra classe que herde de Estrategia.
// Cada politica se cadastra em "registro_estrategias.hpp" no proprio .cpp;
// assim o Controlador e o main nao precisam ser alterados.
class Estrategia {
public:
    virtual ~Estrategia() = default;

    // Devolve os atuadores escolhidos.
    // Se a leitura estiver ausente ou em falha, devolve std::nullopt
    // (ou seja: "nao foi possivel decidir").
    virtual std::optional<Atuadores> decidir(const Aquisicao& aquisicao) = 0;
};

// Politica inicial do trabalho: liga/desliga com histerese.
// "atuais_" guarda a ultima decisao para manter o estado entre os ciclos.
class Histerese : public Estrategia {
public:
    std::optional<Atuadores> decidir(const Aquisicao& aquisicao) override;

private:
    Atuadores atuais_{};
};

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
