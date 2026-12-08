#include "contrato.hpp"
#include "controlador.hpp"
#include "dependencias.hpp"
#include "estrategia.hpp"
#include "gerenciador_comandos_padrao.hpp"
#include "portas.hpp"
#include "regras_alarme.hpp"
#include "registro_estrategias.hpp"

#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// Este teste nao usa arquivos. Ele monta o Controlador com objetos em memoria
// para provar duas propriedades da organizacao:
// 1. o nucleo aceita qualquer implementacao das portas (DIP);
// 2. uma politica e uma regra novas entram sem alterar o Controlador (OCP).

void verificar(bool condicao, const char* mensagem) {
    if (!condicao) {
        throw std::runtime_error(mensagem);
    }
}

Leitura criar_leitura(const std::string& tag, const std::string& tipo,
                      double valor, const std::string& unidade) {
    Leitura leitura;
    leitura.tag = tag;
    leitura.tipo = tipo;
    leitura.valor = valor;
    leitura.unidade = unidade;
    leitura.status = "operando";
    return leitura;
}

Aquisicao aquisicao_base() {
    Aquisicao aquisicao;
    aquisicao.versao = contrato::versao;
    aquisicao.sessao = "sessao-memoria";
    aquisicao.ciclo = 1;
    aquisicao.timestamp = "2026-01-01T00:00:00Z";
    aquisicao.leituras.push_back(criar_leitura("LT-01", "nivel", 40.0, "%"));
    aquisicao.leituras.push_back(
        criar_leitura("TT-01", "temperatura", 20.0, "C"));
    aquisicao.ultimo_comando = 0;
    return aquisicao;
}

// Fonte controlada pelo teste, sem tocar em planta.json.
class FonteFixa : public FonteAquisicao {
public:
    FonteFixa(Aquisicao aquisicao)
        : aquisicao_(std::move(aquisicao)) {}

    void definir(Aquisicao aquisicao) {
        aquisicao_ = std::move(aquisicao);
    }

    Aquisicao ler() const override {
        return aquisicao_;
    }

private:
    Aquisicao aquisicao_;
};

class PublicadorTelemetriaMemoria : public PublicadorTelemetria {
public:
    void publicar(const Aquisicao& aquisicao,
                  const std::vector<Alarme>& alarmes) const override {
        publicacoes += 1;
        ultima = aquisicao;
        ultimos_alarmes = alarmes;
    }

    mutable int publicacoes = 0;
    mutable Aquisicao ultima;
    mutable std::vector<Alarme> ultimos_alarmes;
};

class PublicadorComandoMemoria : public PublicadorComando {
public:
    void publicar(const Comando& comando) const override {
        publicacoes += 1;
        ultimo = comando;
    }

    mutable int publicacoes = 0;
    mutable std::optional<Comando> ultimo;
};

class RepositorioEstadoMemoria : public RepositorioEstado {
public:
    EstadoControlador carregar() const override {
        return estado;
    }

    void salvar(const EstadoControlador& novo) const override {
        estado = novo;
    }

    mutable EstadoControlador estado;
};

class RelogioFixo : public Relogio {
public:
    RelogioFixo(long long agora)
        : agora_(agora) {}

    long long agora_em_segundos() const override {
        return agora_;
    }

private:
    long long agora_;
};

// Politica criada no teste: prova que o Controlador nao depende de Histerese.
class EstrategiaFixa : public Estrategia {
public:
    EstrategiaFixa(Atuadores atuadores)
        : atuadores_(atuadores) {}

    std::optional<Atuadores> decidir(const Aquisicao&) override {
        return atuadores_;
    }

private:
    Atuadores atuadores_;
};

// Regra criada no teste: prova que o catalogo aceita regras novas.
class RegraFixa : public RegraAlarme {
public:
    std::optional<Alarme> avaliar(const Aquisicao&, double,
                                  long long) const override {
        Alarme alarme;
        alarme.codigo = "EXTENSAO";
        alarme.mensagem = "Regra adicionada sem alterar as existentes";
        alarme.severidade = "info";
        return alarme;
    }
};

// Registro feito no proprio teste: prova que uma politica nova aparece na
// fabrica sem editar main, Controlador ou fabrica.cpp.
namespace {

struct RegistroTeste {
    RegistroTeste() {
        registrar_estrategia("teste-arquitetura", [] {
            return std::unique_ptr<Estrategia>(new Histerese());
        });
    }
};

[[maybe_unused]] const RegistroTeste registro_teste;

}  // namespace

int main() {
    try {
        const std::unique_ptr<Estrategia> criada =
            criar_estrategia("teste-arquitetura");
        verificar(criada != nullptr,
                  "o registro deveria criar a estrategia do teste");

        Atuadores desejados;
        desejados.bomba = 42.0;
        desejados.aquecedor = 7.0;

        std::vector<std::unique_ptr<RegraAlarme>> regras;
        regras.push_back(std::unique_ptr<RegraAlarme>(new RegraFixa()));

        FonteFixa* fonte = new FonteFixa(aquisicao_base());
        PublicadorTelemetriaMemoria* telemetria =
            new PublicadorTelemetriaMemoria();
        PublicadorComandoMemoria* comando = new PublicadorComandoMemoria();
        RepositorioEstadoMemoria* estado = new RepositorioEstadoMemoria();

        Dependencias dependencias;
        dependencias.aquisicao.reset(fonte);
        dependencias.telemetria.reset(telemetria);
        dependencias.comando.reset(comando);
        dependencias.estado.reset(estado);
        dependencias.estrategia.reset(new EstrategiaFixa(desejados));
        dependencias.comandos.reset(new GerenciadorComandosPadrao());
        dependencias.alarmes.reset(
            new AvaliadorSequencial(std::move(regras)));
        dependencias.relogio.reset(new RelogioFixo(0));

        Controlador controlador(std::move(dependencias));

        // 1. O nucleo funciona com implementacoes em memoria e a politica
        //    injetada, sem conhecer Histerese nem arquivos.
        verificar(controlador.executar(true, 1.0, 0.0) == 0,
                  "execucao em memoria deveria retornar 0");
        verificar(telemetria->publicacoes == 1,
                  "telemetria deveria ser publicada uma vez");
        verificar(telemetria->ultimos_alarmes.size() == 1 &&
                      telemetria->ultimos_alarmes[0].codigo == "EXTENSAO",
                  "o catalogo deveria usar a regra acrescentada no teste");
        verificar(comando->ultimo.has_value(),
                  "um comando deveria ter sido publicado");
        verificar(comando->ultimo.value().sessao == "sessao-memoria",
                  "o comando deveria usar a sessao da aquisicao");
        verificar(comando->ultimo.value().id == 1,
                  "o primeiro comando deveria ter id 1");
        verificar(comando->ultimo.value().atuadores.bomba == 42.0 &&
                      comando->ultimo.value().atuadores.aquecedor == 7.0,
                  "o comando deveria usar a decisao da politica injetada");
        verificar(estado->estado.id_pendente.has_value() &&
                      estado->estado.id_pendente.value() == 1,
                  "o estado deveria guardar o id pendente");

        // 2. Reprocessar o mesmo ciclo repete o mesmo id; nao cria um novo.
        const int id_anterior = comando->ultimo.value().id;
        verificar(controlador.executar(true, 1.0, 0.0) == 0,
                  "reprocessamento deveria retornar 0");
        verificar(comando->ultimo.value().id == id_anterior,
                  "reprocessar o mesmo ciclo nao pode criar id novo");
        verificar(telemetria->publicacoes == 2,
                  "a telemetria continua sendo republicada");

        // 3. A planta confirma o pendente e entrega um ciclo novo.
        Aquisicao confirmada = aquisicao_base();
        confirmada.ciclo = 2;
        confirmada.ultimo_comando = 1;
        fonte->definir(confirmada);

        verificar(controlador.executar(true, 1.0, 0.0) == 0,
                  "ciclo confirmado deveria retornar 0");
        verificar(comando->ultimo.value().id == 2,
                  "depois da confirmacao, o proximo id deveria ser 2");

        std::cout << "OK: injecao de dependencias, politica e alarme extensivel\n";
        return 0;
    } catch (const std::exception& erro) {
        std::cerr << "FALHOU: " << erro.what() << '\n';
        return 1;
    }
}
