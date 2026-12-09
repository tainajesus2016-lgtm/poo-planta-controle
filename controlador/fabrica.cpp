#include "fabrica.hpp"

#include "gerenciador_comandos_padrao.hpp"
#include "leitores_arquivo.hpp"
#include "publicadores_arquivo.hpp"
#include "regras_alarme.hpp"
#include "registro_estrategias.hpp"
#include "repositorio_estado_arquivo.hpp"

#include <ctime>
#include <string>

namespace {

// Adaptador padrao de tempo: relogio do sistema em segundos desde 1970.
// E pequeno e usado somente aqui; por isso fica junto do composition root,
// sem criar um arquivo proprio para uma unica funcao.
class RelogioSistema : public Relogio {
public:
    long long agora_em_segundos() const override {
        return static_cast<long long>(std::time(nullptr));
    }
};

}  // namespace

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
