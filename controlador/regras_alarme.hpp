#pragma once

#include <memory>
#include <optional>
#include <vector>

#include "modelo.hpp"

// Padrao Strategy aplicado aos alarmes.
//
// Cada regra responde por uma condicao e devolve no maximo um alarme.
// O catalogo (AvaliadorSequencial) so percorre as regras na ordem recebida.
// Para criar um alarme novo, implemente RegraAlarme e acrescente a regra em
// criar_regras_padrao(); nenhuma regra existente precisa ser alterada.

class RegraAlarme {
public:
    virtual ~RegraAlarme() = default;

    // "obsolescencia" e "agora" sao passados explicitamente para que a regra
    // nao dependa de relogio global nem de estado escondido.
    virtual std::optional<Alarme> avaliar(const Aquisicao& aquisicao,
                                          double obsolescencia,
                                          long long agora) const = 0;
};

// Porta do avaliador: o Controlador depende desta interface.
class AvaliadorAlarmes {
public:
    virtual ~AvaliadorAlarmes() = default;
    virtual std::vector<Alarme> avaliar(const Aquisicao& aquisicao,
                                        double obsolescencia,
                                        long long agora) const = 0;
};

// Implementacao que aplica todas as regras na ordem em que foram registradas.
// A ordem e deterministica, como o contrato exige.
class AvaliadorSequencial : public AvaliadorAlarmes {
public:
    AvaliadorSequencial(std::vector<std::unique_ptr<RegraAlarme>> regras);

    std::vector<Alarme> avaliar(const Aquisicao& aquisicao, double obsolescencia,
                                long long agora) const override;

private:
    std::vector<std::unique_ptr<RegraAlarme>> regras_;
};

// Catalogo padrao de alarmes, na ordem deterministica do contrato.
//
// As implementacoes concretas das regras ficam neste mesmo modulo, mas cada
// uma continua sendo uma classe independente de RegraAlarme. Para um alarme
// novo, implemente a classe em um arquivo proprio e acrescente uma linha em
// criar_regras_padrao().
std::vector<std::unique_ptr<RegraAlarme>> criar_regras_padrao();
