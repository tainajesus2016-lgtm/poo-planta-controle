#include "regras_alarme.hpp"

#include "contrato.hpp"
#include "tempo.hpp"

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace {

const Leitura* buscar_leitura(const Aquisicao& aquisicao,
                              const std::string& tag) {
    for (const Leitura& leitura : aquisicao.leituras) {
        if (leitura.tag == tag) {
            return &leitura;
        }
    }
    return nullptr;
}

std::optional<Alarme> criar_alarme(const std::string& codigo,
                                   const std::string& mensagem,
                                   const std::string& severidade) {
    Alarme alarme;
    alarme.codigo = codigo;
    alarme.mensagem = mensagem;
    alarme.severidade = severidade;
    return alarme;
}

// Cada regra abaixo responde por uma linha da tabela do contrato.
// Para criar um alarme novo, copie o formato de uma destas classes.

class RegraNivelBaixo : public RegraAlarme {
public:
    std::optional<Alarme> avaliar(const Aquisicao& aquisicao, double,
                                  long long) const override {
        const Leitura* nivel = buscar_leitura(aquisicao, "LT-01");
        if (nivel != nullptr && nivel->valor.has_value() &&
            nivel->valor.value() < contrato::nivel_liga) {
            return criar_alarme("NIVEL_BAIXO",
                                "Nivel abaixo da faixa operacional", "aviso");
        }
        return std::nullopt;
    }
};

class RegraNivelAlto : public RegraAlarme {
public:
    std::optional<Alarme> avaliar(const Aquisicao& aquisicao, double,
                                  long long) const override {
        const Leitura* nivel = buscar_leitura(aquisicao, "LT-01");
        if (nivel != nullptr && nivel->valor.has_value() &&
            nivel->valor.value() > contrato::nivel_desliga) {
            return criar_alarme("NIVEL_ALTO",
                                "Nivel acima da faixa operacional", "aviso");
        }
        return std::nullopt;
    }
};

class RegraTemperaturaBaixa : public RegraAlarme {
public:
    std::optional<Alarme> avaliar(const Aquisicao& aquisicao, double,
                                  long long) const override {
        const Leitura* temperatura = buscar_leitura(aquisicao, "TT-01");
        if (temperatura != nullptr && temperatura->valor.has_value() &&
            temperatura->valor.value() < contrato::temperatura_liga) {
            return criar_alarme("TEMPERATURA_BAIXA",
                                "Temperatura abaixo da faixa operacional",
                                "aviso");
        }
        return std::nullopt;
    }
};

class RegraTemperaturaAlta : public RegraAlarme {
public:
    std::optional<Alarme> avaliar(const Aquisicao& aquisicao, double,
                                  long long) const override {
        const Leitura* temperatura = buscar_leitura(aquisicao, "TT-01");
        if (temperatura != nullptr && temperatura->valor.has_value() &&
            temperatura->valor.value() > contrato::temperatura_desliga) {
            return criar_alarme("TEMPERATURA_ALTA",
                                "Temperatura acima da faixa operacional",
                                "aviso");
        }
        return std::nullopt;
    }
};

class RegraLeituraFalha : public RegraAlarme {
public:
    std::optional<Alarme> avaliar(const Aquisicao& aquisicao, double,
                                  long long) const override {
        for (const Leitura& leitura : aquisicao.leituras) {
            if (leitura.status == "falha") {
                return criar_alarme("LEITURA_FALHA",
                                    "Ha leitura com status de falha",
                                    "critico");
            }
        }
        return std::nullopt;
    }
};

class RegraLeituraAusente : public RegraAlarme {
public:
    std::optional<Alarme> avaliar(const Aquisicao& aquisicao, double,
                                  long long) const override {
        if (buscar_leitura(aquisicao, "LT-01") == nullptr ||
            buscar_leitura(aquisicao, "TT-01") == nullptr) {
            return criar_alarme("LEITURA_AUSENTE",
                                "Falta leitura obrigatoria LT-01 ou TT-01",
                                "critico");
        }
        return std::nullopt;
    }
};

class RegraComandoRejeitado : public RegraAlarme {
public:
    std::optional<Alarme> avaliar(const Aquisicao& aquisicao, double,
                                  long long) const override {
        bool rejeitado = aquisicao.erro_comando.has_value();
        if (aquisicao.motivo_seguro.has_value()) {
            const std::string motivo = aquisicao.motivo_seguro.value();
            if (motivo == "comando_invalido" || motivo == "comando_expirado") {
                rejeitado = true;
            }
        }
        if (rejeitado) {
            return criar_alarme("COMANDO_REJEITADO",
                                "Comando ausente, invalido ou expirado",
                                "aviso");
        }
        return std::nullopt;
    }
};

class RegraDadosObsoletos : public RegraAlarme {
public:
    std::optional<Alarme> avaliar(const Aquisicao& aquisicao,
                                  double obsolescencia,
                                  long long agora) const override {
        if (dados_obsoletos(aquisicao.timestamp, obsolescencia, agora)) {
            return criar_alarme(
                "DADOS_OBSOLETOS",
                "Aquisicao mais antiga que o limite de obsolescencia", "aviso");
        }
        return std::nullopt;
    }
};

}  // namespace

// O construtor recebe a lista por valor e transfere a posse para o membro.
// std::move e necessario aqui porque a lista contem std::unique_ptr.
AvaliadorSequencial::AvaliadorSequencial(
    std::vector<std::unique_ptr<RegraAlarme>> regras)
    : regras_(std::move(regras)) {}

std::vector<Alarme> AvaliadorSequencial::avaliar(const Aquisicao& aquisicao,
                                                 double obsolescencia,
                                                 long long agora) const {
    std::vector<Alarme> alarmes;
    for (const std::unique_ptr<RegraAlarme>& regra : regras_) {
        const std::optional<Alarme> alarme =
            regra->avaliar(aquisicao, obsolescencia, agora);
        if (alarme.has_value()) {
            alarmes.push_back(alarme.value());
        }
    }
    return alarmes;
}

std::vector<std::unique_ptr<RegraAlarme>> criar_regras_padrao() {
    std::vector<std::unique_ptr<RegraAlarme>> regras;

    // A ordem deve seguir a tabela do contrato. Assim o JSON fica estavel e a
    // comparacao em testes nao depende de sorte.
    regras.push_back(std::unique_ptr<RegraAlarme>(new RegraNivelBaixo()));
    regras.push_back(std::unique_ptr<RegraAlarme>(new RegraNivelAlto()));
    regras.push_back(std::unique_ptr<RegraAlarme>(new RegraTemperaturaBaixa()));
    regras.push_back(std::unique_ptr<RegraAlarme>(new RegraTemperaturaAlta()));
    regras.push_back(std::unique_ptr<RegraAlarme>(new RegraLeituraFalha()));
    regras.push_back(std::unique_ptr<RegraAlarme>(new RegraLeituraAusente()));
    regras.push_back(std::unique_ptr<RegraAlarme>(new RegraComandoRejeitado()));
    regras.push_back(std::unique_ptr<RegraAlarme>(new RegraDadosObsoletos()));

    return regras;
}
