#include "relogio_sistema.hpp"

#include <ctime>

long long RelogioSistema::agora_em_segundos() const {
    return static_cast<long long>(std::time(nullptr));
}
