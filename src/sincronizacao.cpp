#include "sincronizacao.hpp"
#include <cerrno>
#include <cstdlib>
#include <cassert>

sem_t cristais, combate;

void esperar(sem_t& s) {
    while (sem_wait(&s) != 0) {
        if (errno != EINTR) std::abort();
    }
}

Guarda::Guarda(sem_t& s):s(s) { esperar(s); }
Guarda::~Guarda() { sem_post(&s); }

bool iniciarSemaforos() {
    if (sem_init(&cristais, 0, 2) != 0) return false;
    if (sem_init(&combate, 0, 1) != 0) {
        sem_destroy(&cristais);
        return false;
    }
    return true;
}

// Só chamar após o join de todas as threads.
void finalizarSemaforos() {
    int valor = -1;
    sem_getvalue(&cristais, &valor);
    assert(valor == 2);
    sem_destroy(&combate);
    sem_destroy(&cristais);
}
