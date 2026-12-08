#include "controlador.hpp"

#include "contrato.hpp"
#include "fabrica.hpp"
#include "tempo.hpp"

#include <chrono>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

Controlador::Controlador(Dependencias dependencias)
    : dependencias_(std::move(dependencias)) {}

Controlador::Controlador(std::string pasta_dados)
    : Controlador(
          dependencias_padrao(pasta_dados, contrato::estrategia_padrao)) {}

std::optional<Atuadores> Controlador::decidir(const Aquisicao& aquisicao) {
    // A decisao automatica tambem funciona como validacao da aquisicao:
    // leitura ausente ou em falha continua impedindo qualquer comando.
    const std::optional<Atuadores> automatica =
        dependencias_.estrategia->decidir(aquisicao);
    if (!automatica.has_value()) {
        return std::nullopt;
    }

    if (!dependencias_.operador) {
        return automatica;
    }

    try {
        const std::optional<SolicitacaoOperador> solicitacao =
            dependencias_.operador->ler();
        if (solicitacao.has_value() && solicitacao->manual) {
            return solicitacao->atuadores;
        }
    } catch (const std::exception& erro) {
        // Um arquivo de operador invalido nao pode derrubar o controle.
        std::cerr << "AVISO: pedido do operador ignorado: " << erro.what()
                  << '\n';
    }

    return automatica;
}

// Processa uma aquisicao: avalia alarmes, decide, reconcilia o estado e grava.
// Devolve o codigo de saida de uma execucao --uma-vez.
int Controlador::processar(double obsolescencia) {
    Aquisicao aquisicao;
    try {
        aquisicao = dependencias_.aquisicao->ler();
    } catch (const std::exception& erro) {
        std::cerr << "ERRO DE AQUISICAO: " << erro.what() << '\n';
        return 3;
    }

    // Um unico instante por ciclo evita que alarme e estado discordem sobre
    // "agora" quando o ciclo atravessa a virada do segundo.
    const long long agora = dependencias_.relogio->agora_em_segundos();
    const bool obsoleto =
        dados_obsoletos(aquisicao.timestamp, obsolescencia, agora);
    const std::vector<Alarme> alarmes =
        dependencias_.alarmes->avaliar(aquisicao, obsolescencia, agora);

    // A politica sempre acompanha a leitura, mesmo quando nao pode publicar.
    const std::optional<Atuadores> decisao = decidir(aquisicao);

    const EstadoControlador estado = dependencias_.estado->carregar();
    const GerenciadorComandos::Resultado resultado =
        dependencias_.comandos->avaliar(estado, aquisicao, decisao, obsoleto);

    // O estado vem antes do comando: se a publicacao falhar, ele permite
    // repetir exatamente o mesmo id na proxima execucao.
    try {
        dependencias_.estado->salvar(resultado.estado);
    } catch (const std::exception& erro) {
        std::cerr << "ERRO AO GRAVAR ESTADO: " << erro.what() << '\n';
        return 4;
    }

    if (resultado.comando.has_value()) {
        try {
            dependencias_.comando->publicar(resultado.comando.value());
        } catch (const std::exception& erro) {
            std::cerr << "ERRO AO GRAVAR COMANDO: " << erro.what() << '\n';
            return 4;
        }
    }

    try {
        dependencias_.telemetria->publicar(aquisicao, alarmes);
    } catch (const std::exception& erro) {
        std::cerr << "ERRO AO GRAVAR TELEMETRIA: " << erro.what() << '\n';
        return 4;
    }

    return 0;
}

int Controlador::executar(bool uma_vez, double intervalo,
                          double obsolescencia) {
    if (uma_vez) {
        return processar(obsolescencia);
    }

    // Modo continuo: uma falha transitoria nao apaga a telemetria anterior.
    while (true) {
        try {
            processar(obsolescencia);
        } catch (const std::exception& erro) {
            std::cerr << "ERRO NO CICLO: " << erro.what() << '\n';
        }

        std::this_thread::sleep_for(std::chrono::duration<double>(intervalo));
    }
}
