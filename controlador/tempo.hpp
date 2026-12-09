#pragma once

#include <string>

// Conversao e validacao do timestamp UTC do contrato: AAAA-MM-DDTHH:MM:SSZ.

void validar_timestamp(const std::string& texto);
long long segundos_do_timestamp(const std::string& texto);
long long idade_dos_dados(const std::string& timestamp, long long agora);
bool dados_obsoletos(const std::string& timestamp, double obsolescencia,
                     long long agora);
