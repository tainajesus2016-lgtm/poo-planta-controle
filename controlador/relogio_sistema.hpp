#pragma once

#include "portas.hpp"

// Adaptador padrao de tempo: relogio do sistema em segundos desde 1970.
class RelogioSistema : public Relogio {
public:
    long long agora_em_segundos() const override;
};
