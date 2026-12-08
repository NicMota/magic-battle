#pragma once
// Ponto de entrada POSIX de cada mago.
void* rotina(void* arg);
// Cria e aguarda as quatro threads. Retorna false se alguma criação falhar.
bool executarThreads();
