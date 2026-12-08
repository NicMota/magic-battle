#include "estado.hpp"
#include "sincronizacao.hpp"
#include <iostream>
#include <thread>
#include <chrono>
using namespace std;

array<Mago,4> magos;
const array<string,4> nomes={"nic", "fefabiano", "juam", "neves"};
bool fim=false, desistiu=false, automatico=false;
int ocupados=0, picoOcupacao=0, vencedor=-1;
int pausa=1000;
int jogador=-1; // escolhido antes de criar as threads; imutavel durante a partida
deque<string> historico;
// Chamado dentro da regiao critica. Apenas o jogador desenha o painel.
void registrar(const string& msg){
    historico.push_back(msg);
    if(historico.size()>6) historico.pop_front();
    if(automatico) cout<<msg<<'\n';
}
void dormir(int ms){ this_thread::sleep_for(chrono::milliseconds(ms)); }
void verificar(){ // chamada somente com combate adquirido
    int vivos=0, ultimo=-1;
    for(int i=0;i<4;i++) if(magos[i].vida>0){ vivos++; ultimo=i; }
    if(vivos<=1){ fim=true; vencedor=ultimo; }
}
bool ativo(int i){ Guarda g(combate); return !fim && magos[i].vida>0; }
