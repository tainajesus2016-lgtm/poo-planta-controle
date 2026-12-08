#pragma once

#include <optional>
#include <string>

#include "dependencias.hpp"

// Nucleo do programa: le, decide, reconcilia e publica.
//
// O Controlador conhece somente as portas de Dependencias. Nao inclui
// "arquivos.hpp", "leitores_arquivo.hpp" nem qualquer adaptador concreto.
// Para trocar uma peca, mude a fabrica; para acrescentar comportamento,
// implemente uma interface.
class Controlador {
public:
    Controlador(Dependencias dependencias);

    // Atalho de compatibilidade: monta as dependencias padrao para uma pasta.
    // A ligacao concreta acontece na fabrica, nao aqui.
    Controlador(std::string pasta_dados);

    // Retorna o codigo de saida do programa.
    // 0 = sucesso; 3 = entrada invalida; 4 = falha ao gravar; 5 = erro interno.
    int executar(bool uma_vez, double intervalo, double obsolescencia);

private:
    int processar(double obsolescencia);

    // Aplica o pedido manual apenas quando a aquisicao permite decidir.
    // Sem pedido valido, devolve a decisao da politica automatica.
    std::optional<Atuadores> decidir(const Aquisicao& aquisicao);

    Dependencias dependencias_;
};
