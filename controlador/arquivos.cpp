#include "arquivos.hpp"

Arquivos::Arquivos(std::string pasta)
    : leitor_(pasta),
      telemetria_(pasta),
      comando_(pasta),
      estado_(pasta) {}

Aquisicao Arquivos::ler_planta() const {
    return leitor_.ler();
}

void Arquivos::gravar_telemetria(const Aquisicao& aquisicao,
                                 const std::vector<Alarme>& alarmes) const {
    telemetria_.publicar(aquisicao, alarmes);
}

void Arquivos::gravar_comando(const Comando& comando) const {
    comando_.publicar(comando);
}

EstadoControlador Arquivos::carregar_estado() const {
    return estado_.carregar();
}

void Arquivos::salvar_estado(const EstadoControlador& estado) const {
    estado_.salvar(estado);
}
