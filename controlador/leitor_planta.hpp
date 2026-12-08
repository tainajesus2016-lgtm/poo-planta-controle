#pragma once

#include <string>

#include "portas.hpp"

// Adaptador de entrada: le e valida planta.json.
class LeitorPlanta : public FonteAquisicao {
public:
    LeitorPlanta(std::string pasta);

    Aquisicao ler() const override;

private:
    std::string pasta_;
};
