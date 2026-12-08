#pragma once
#include <array>
#include <string>
#include <deque>

struct Mago {
    int vida=100, mana=50;
    std::string estado="Em combate";
};

// Estado mutável compartilhado: proteger com o semáforo combate.
// Configuração (jogador, automatico, pausa) é definida antes das threads.
extern std::array<Mago,4> magos;
extern const std::array<std::string,4> nomes;
extern bool fim, desistiu, automatico;
extern int ocupados, picoOcupacao, vencedor, pausa, jogador;
extern std::deque<std::string> historico;
constexpr int INTERVALO_BOTS=12000;

void registrar(const std::string& msg); // requer combate adquirido
void verificar(); // requer combate adquirido
bool ativo(int i);
void dormir(int ms);
