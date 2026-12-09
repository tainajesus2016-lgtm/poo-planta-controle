#pragma once

#include <string>

#include "portas.hpp"

// Adaptador do estado interno: persiste controlador_estado.json.
// Poderia ser trocado por memoria, banco ou variavel de ambiente sem alterar
// o Controlador, que so conhece a porta RepositorioEstado.
class RepositorioEstadoArquivo : public RepositorioEstado {
public:
    RepositorioEstadoArquivo(std::string pasta);

    EstadoControlador carregar() const override;
    void salvar(const EstadoControlador& estado) const override;

private:
    std::string pasta_;
};
