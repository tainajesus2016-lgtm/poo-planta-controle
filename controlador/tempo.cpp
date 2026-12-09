#include "tempo.hpp"

#include "json_util.hpp"

#include <cstddef>
#include <string>

// Funcoes auxiliares deste arquivo: leitura de digitos e calendario.

namespace {

int ler_dois_digitos(const std::string& texto, std::size_t posicao) {
    return (texto[posicao] - '0') * 10 + (texto[posicao + 1] - '0');
}

bool eh_digito(char caractere) {
    return caractere >= '0' && caractere <= '9';
}

bool eh_bissexto(int ano) {
    return (ano % 4 == 0 && ano % 100 != 0) || ano % 400 == 0;
}

int dias_no_mes(int mes, int ano) {
    if (mes == 2) {
        return eh_bissexto(ano) ? 29 : 28;
    }
    if (mes == 4 || mes == 6 || mes == 9 || mes == 11) {
        return 30;
    }
    return 31;
}

// Converte uma data para o numero de dias desde 1970-01-01.
// Algoritmo de Howard Hinnant, valido tambem para datas anteriores a 1970.
long long dias_desde_1970(int ano, int mes, int dia) {
    long long a = ano;
    long long m = mes;
    if (m <= 2) {
        a = a - 1;
        m = m + 12;
    }

    const long long era = (a >= 0 ? a : a - 399) / 400;
    const long long ano_era = a - era * 400;
    const long long dia_do_ano =
        (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + dia - 1;
    const long long dia_era =
        ano_era * 365 + ano_era / 4 - ano_era / 100 + dia_do_ano;
    return era * 146097 + dia_era - 719468;
}

}  // namespace

void validar_timestamp(const std::string& texto) {
    const std::string formato =
        "timestamp deve usar o formato AAAA-MM-DDTHH:MM:SSZ";
    exigir_json(texto.size() == 20, formato);

    exigir_json(texto[4] == '-' && texto[7] == '-' && texto[10] == 'T' &&
                    texto[13] == ':' && texto[16] == ':' && texto[19] == 'Z',
                formato);

    for (std::size_t i = 0; i < texto.size(); ++i) {
        if (i == 4 || i == 7 || i == 10 || i == 13 || i == 16 || i == 19) {
            continue;
        }
        exigir_json(eh_digito(texto[i]), formato);
    }

    const int ano = ler_dois_digitos(texto, 0) * 100 + ler_dois_digitos(texto, 2);
    const int mes = ler_dois_digitos(texto, 5);
    const int dia = ler_dois_digitos(texto, 8);
    const int hora = ler_dois_digitos(texto, 11);
    const int minuto = ler_dois_digitos(texto, 14);
    const int segundo = ler_dois_digitos(texto, 17);

    exigir_json(mes >= 1 && mes <= 12, "timestamp tem mes invalido");
    exigir_json(dia >= 1 && dia <= dias_no_mes(mes, ano),
                "timestamp tem dia invalido");
    exigir_json(hora >= 0 && hora <= 23, "timestamp tem hora invalida");
    exigir_json(minuto >= 0 && minuto <= 59, "timestamp tem minuto invalido");
    exigir_json(segundo >= 0 && segundo <= 59,
                "timestamp tem segundo invalido");
}

long long segundos_do_timestamp(const std::string& texto) {
    const int ano = (texto[0] - '0') * 1000 + (texto[1] - '0') * 100 +
                    (texto[2] - '0') * 10 + (texto[3] - '0');
    const int mes = ler_dois_digitos(texto, 5);
    const int dia = ler_dois_digitos(texto, 8);
    const int hora = ler_dois_digitos(texto, 11);
    const int minuto = ler_dois_digitos(texto, 14);
    const int segundo = ler_dois_digitos(texto, 17);

    return dias_desde_1970(ano, mes, dia) * 86400 + hora * 3600 + minuto * 60 +
           segundo;
}

long long idade_dos_dados(const std::string& timestamp, long long agora) {
    return agora - segundos_do_timestamp(timestamp);
}

bool dados_obsoletos(const std::string& timestamp, double obsolescencia,
                     long long agora) {
    if (obsolescencia <= 0.0) {
        return false;
    }
    return idade_dos_dados(timestamp, agora) > obsolescencia;
}
