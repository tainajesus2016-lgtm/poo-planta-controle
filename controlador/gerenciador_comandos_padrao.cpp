#include "gerenciador_comandos_padrao.hpp"

#include "contrato.hpp"

#include <algorithm>
#include <optional>

namespace {

void limpar_pendente(EstadoControlador& estado) {
    estado.id_pendente = std::nullopt;
    estado.ciclo_emissao = 0;
    estado.atuadores_pendentes = std::nullopt;
}

Comando montar_comando(const Aquisicao& aquisicao, int id,
                       const Atuadores& atuadores) {
    Comando comando;
    comando.versao = contrato::versao;
    comando.sessao = aquisicao.sessao;
    comando.id = id;
    comando.atuadores = atuadores;
    return comando;
}

}  // namespace

GerenciadorComandos::Resultado GerenciadorComandosPadrao::avaliar(
    EstadoControlador estado, const Aquisicao& aquisicao,
    const std::optional<Atuadores>& decisao, bool obsoleto) const {
    // Sessao nova: descarta o ciclo anterior e reinicia os ids pela planta.
    if (estado.sessao != aquisicao.sessao) {
        estado = EstadoControlador();
        estado.sessao = aquisicao.sessao;
        estado.ultimo_id_confirmado = aquisicao.ultimo_comando;
    } else {
        // Mesma sessao: confirma ou expira o comando pendente.
        if (estado.id_pendente.has_value()) {
            const int pendente = estado.id_pendente.value();
            if (aquisicao.ultimo_comando >= pendente) {
                if (pendente > estado.ultimo_id_confirmado) {
                    estado.ultimo_id_confirmado = pendente;
                }
                limpar_pendente(estado);
            } else if (aquisicao.ciclo - estado.ciclo_emissao >=
                       contrato::timeout_comando_ciclos) {
                limpar_pendente(estado);
            }
        }
    }

    if (aquisicao.ultimo_comando > estado.ultimo_id_confirmado) {
        estado.ultimo_id_confirmado = aquisicao.ultimo_comando;
    }

    const bool aquisicao_nova = estado.ultimo_ciclo_processado != aquisicao.ciclo;
    const bool aquisicao_regressiva =
        aquisicao.ciclo < estado.ultimo_ciclo_processado;
    const bool pode_publicar = decisao.has_value() && !obsoleto;

    Resultado resultado;
    if (estado.id_pendente.has_value() &&
        estado.atuadores_pendentes.has_value()) {
        // Enquanto o pendente nao for confirmado ou expirar, repete o mesmo id.
        if (pode_publicar) {
            resultado.comando = montar_comando(
                aquisicao, estado.id_pendente.value(),
                estado.atuadores_pendentes.value());
        }
    } else if (aquisicao_nova && !aquisicao_regressiva && pode_publicar) {
        // Comando novo somente em aquisicao nova.
        const int base =
            std::max(aquisicao.ultimo_comando, estado.ultimo_id_confirmado);
        const int novo_id = base + 1;

        estado.id_pendente = novo_id;
        estado.ciclo_emissao = aquisicao.ciclo;
        estado.atuadores_pendentes = decisao.value();

        resultado.comando = montar_comando(aquisicao, novo_id, decisao.value());
    }

    if (!aquisicao_regressiva) {
        estado.ultimo_ciclo_processado = aquisicao.ciclo;
    }

    resultado.estado = estado;
    return resultado;
}
