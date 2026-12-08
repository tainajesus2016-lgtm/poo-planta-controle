#include "fabrica.hpp"

#include "alarmes_padrao.hpp"
#include "gerenciador_comandos_padrao.hpp"
#include "leitor_operador.hpp"
#include "leitor_planta.hpp"
#include "publicadores_arquivo.hpp"
#include "registro_estrategias.hpp"
#include "relogio_sistema.hpp"
#include "repositorio_estado_arquivo.hpp"

#include <string>

Dependencias dependencias_padrao(const std::string& pasta,
                                 const std::string& estrategia) {
    Dependencias dependencias;

    dependencias.aquisicao.reset(new LeitorPlanta(pasta));
    dependencias.telemetria.reset(new PublicadorTelemetriaArquivo(pasta));
    dependencias.comando.reset(new PublicadorComandoArquivo(pasta));
    dependencias.estado.reset(new RepositorioEstadoArquivo(pasta));
    dependencias.estrategia = criar_estrategia(estrategia);
    dependencias.comandos.reset(new GerenciadorComandosPadrao());
    dependencias.alarmes.reset(new AvaliadorSequencial(criar_regras_padrao()));
    dependencias.relogio.reset(new RelogioSistema());
    dependencias.operador.reset(new LeitorOperador(pasta));

    return dependencias;
}
