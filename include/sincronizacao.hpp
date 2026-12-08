#pragma once
#include <semaphore.h>

extern sem_t cristais, combate;

// Aguarda uma permissão, repetindo somente quando interrompido por sinal.
void esperar(sem_t& s);

// Exclusão mútua com liberação automática ao sair da região crítica.
struct Guarda {
    sem_t& s;
    explicit Guarda(sem_t& s);
    ~Guarda();
    Guarda(const Guarda&)=delete;
    Guarda& operator=(const Guarda&)=delete;
};

bool iniciarSemaforos();
void finalizarSemaforos();
