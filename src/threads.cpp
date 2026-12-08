#include "threads.hpp"
#include "estado.hpp"
#include "sincronizacao.hpp"
#include "combate.hpp"
#include "interface.hpp"
#include <pthread.h>
#include <random>
#include <iostream>
#include <cstdio>
#include <cerrno>
#include <poll.h>
#include <unistd.h>
using namespace std;

void* rotina(void* arg){
    int i=*static_cast<int*>(arg);
    mt19937 rng(1234u+i+(automatico?0u:random_device{}()));
    if(automatico) recarregar(i);
    else if(i!=jogador){ for(int t=0;t<INTERVALO_BOTS+i*1500 && ativo(i);t+=100) dormir(100); }
    while(ativo(i)){
        if(i==jogador && !automatico){
            { Guarda g(combate); painel(); }
            string linha;
            while(ativo(i)){
                pollfd p{STDIN_FILENO,POLLIN,0};
                int r=poll(&p,1,200);
                if(r<0 && errno==EINTR) continue;
                if(r<0 || (r>0 && !getline(cin,linha))){ Guarda g(combate); fim=true; desistiu=true; return nullptr; }
                if(r>0) break;
            }
            if(!ativo(i)) break;
            int acao=-1, alvo=-1; if(sscanf(linha.c_str(),"%d %d",&acao,&alvo)<1) continue;
            if(acao==0){ Guarda g(combate); fim=true; desistiu=true; break; }
            if(acao==5) continue;
            if(acao<1 || acao>4){ Guarda g(combate); registrar("Comando invalido."); continue; }
            agir(i,acao,alvo-1);
            dormir(pausa/2);
        } else {
            int acao=1, alvo=-1;
            { Guarda g(combate);
                if(fim || !magos[i].vida) break;
                auto& m=magos[i];
                if(m.mana<15) acao=4;
                else if(!automatico && m.vida<=50 && rng()%4==0) acao=3;
                else { acao=(m.mana>=25 && rng()%2==0)?2:1; array<int,3> alvos{}; int n=0; for(int j=0;j<4;j++) if(j!=i && magos[j].vida) alvos[n++]=j; if(n) alvo=alvos[rng()%n]; }
            }
            agir(i,acao,alvo);
            int espera=automatico?pausa+(rng()%(pausa+1)):INTERVALO_BOTS+(rng()%4001);
            for(int t=0;t<espera && ativo(i);t+=automatico?10:100) dormir(automatico?10:100);
        }
    }
    return nullptr;
}
bool executarThreads(){
    array<pthread_t,4> threads{}; array<int,4> ids{0,1,2,3}; int criadas=0;
    for(int i=0;i<4;i++){
        if(pthread_create(&threads[i],nullptr,rotina,&ids[i])!=0){ Guarda g(combate); fim=true; desistiu=true; break; }
        ++criadas;
    }
    for(int i=0;i<criadas;i++) pthread_join(threads[i],nullptr);
    return criadas==4;
}
