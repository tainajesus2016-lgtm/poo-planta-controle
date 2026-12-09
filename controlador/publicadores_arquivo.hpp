#pragma once

#include <string>

#include "portas.hpp"

// Adaptadores de saida: gravam os documentos JSON do contrato.
// Cada classe publica um unico tipo de documento, como pede a
// responsabilidade unica. Um destino novo (TCP, MQTT, banco) entra como outra
// implementacao das mesmas portas, sem alterar estas classes.

class PublicadorTelemetriaArquivo : public PublicadorTelemetria {
public:
    PublicadorTelemetriaArquivo(std::string pasta);

    void publicar(const Aquisicao& aquisicao,
                  const std::vector<Alarme>& alarmes) const override;

private:
    std::string pasta_;
};

class PublicadorComandoArquivo : public PublicadorComando {
public:
    PublicadorComandoArquivo(std::string pasta);

    void publicar(const Comando& comando) const override;

private:
    std::string pasta_;
};
