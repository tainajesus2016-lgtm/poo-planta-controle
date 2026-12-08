#pragma once

#include <string>
#include <vector>

#include "leitores_arquivo.hpp"
#include "modelo.hpp"
#include "publicadores_arquivo.hpp"
#include "repositorio_estado_arquivo.hpp"

// Fachada de compatibilidade para os testes e para usos antigos.
//
// Ela nao concentra mais a implementacao: apenas delega aos adaptadores.
// Codigo novo deve preferir as portas de "portas.hpp" e a fabrica; assim
// trocar um destino nao exige mexer nesta classe.
class Arquivos {
public:
    Arquivos(std::string pasta);

    // planta.json
    Aquisicao ler_planta() const;

    // telemetria.json
    void gravar_telemetria(const Aquisicao& aquisicao,
                           const std::vector<Alarme>& alarmes) const;

    // comando_planta.json
    void gravar_comando(const Comando& comando) const;

    // controlador_estado.json
    EstadoControlador carregar_estado() const;
    void salvar_estado(const EstadoControlador& estado) const;

private:
    LeitorPlanta leitor_;
    PublicadorTelemetriaArquivo telemetria_;
    PublicadorComandoArquivo comando_;
    RepositorioEstadoArquivo estado_;
};
