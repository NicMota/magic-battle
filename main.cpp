#include <pthread.h>
#include <semaphore.h>
#include <cerrno>
#include <cstdlib>
#include <cstdio>
#include <iostream>
#include <string>
#include <array>
#include <algorithm>
#include <random>
#include <thread>
#include <chrono>
#include <poll.h>
#include <unistd.h>
#include <cassert>
using namespace std;

sem_t cristais, combate;
void esperar(sem_t& s) { while (sem_wait(&s) != 0) { if(errno != EINTR) abort(); } }
struct Guarda {
    sem_t& s;
    explicit Guarda(sem_t& s):s(s) { esperar(s); }
    ~Guarda(){ sem_post(&s); }
    Guarda(const Guarda&)=delete;
};
struct Mago { int vida=100, mana=50; string estado="Em combate"; };
array<Mago,4> magos;
const array<string,4> nomes={"nic", "fefabiano", "juam", "neves"};
bool fim=false, desistiu=false, automatico=false;
int ocupados=0, picoOcupacao=0, vencedor=-1;
int pausa=1000;
void dormir(int ms){ this_thread::sleep_for(chrono::milliseconds(ms)); }
void verificar(){ // chamada somente com combate adquirido
    int vivos=0, ultimo=-1;
    for(int i=0;i<4;i++) if(magos[i].vida>0){ vivos++; ultimo=i; }
    if(vivos<=1){ fim=true; vencedor=ultimo; }
}
bool ativo(int i){ Guarda g(combate); return !fim && magos[i].vida>0; }
void painel(){ // chamada sob protecao do semaforo binario ou apos join
    cout<<"\n======= MAGIC BATTLE =======\n";
    for(int i=0;i<4;i++) cout<<i+1<<". "<<nomes[i]<<" | HP ["<<string(magos[i].vida/10,'#')<<string(10-magos[i].vida/10,'.')<<"] "<<magos[i].vida<<" | Mana "<<magos[i].mana<<" | "<<magos[i].estado<<'\n';
    cout<<"Cristais ocupados: "<<ocupados<<"/2\n";
}
void recarregar(int i){
    { Guarda g(combate); if(fim || !magos[i].vida) return; magos[i].estado="Aguardando cristal"; cout<<nomes[i]<<" solicita cristal.\n"; }
    // Nunca esperar pelo cristal mantendo o semaforo de combate.
    esperar(cristais);
    {
        Guarda g(combate);
        if(fim || !magos[i].vida){ sem_post(&cristais); return; }
        ++ocupados; picoOcupacao=max(picoOcupacao,ocupados); assert(ocupados<=2);
        magos[i].estado="Recarregando";
        cout<<nomes[i]<<" adquiriu cristal ("<<ocupados<<"/2).\n";
    }
    dormir(3*pausa);
    {
        Guarda g(combate);
        if(!fim && magos[i].vida){ magos[i].mana=min(50,magos[i].mana+30); magos[i].estado="Em combate"; }
        --ocupados;
        cout<<nomes[i]<<" liberou cristal ("<<ocupados<<"/2).\n";
        sem_post(&cristais);
    }
}
void agir(int i,int acao,int alvo){
    if(acao==4){ recarregar(i); return; }
    Guarda g(combate); // regiao critica
    if(fim || !magos[i].vida) return;
    auto& m=magos[i];
    if(acao==3){ if(m.mana<10 || m.vida==100) return; m.mana-=10; m.vida=min(100,m.vida+20); cout<<nomes[i]<<" se curou.\n"; return; }
    if(acao!=1 && acao!=2) return;
    if(alvo<0 || alvo>=4 || alvo==i || !magos[alvo].vida) return;
    int custo=acao==1?15:25, dano=acao==1?20:35;
    if(m.mana<custo){ if(i==0) cout<<"Mana insuficiente!\n"; return; }
    m.mana-=custo;
    auto& a=magos[alvo]; a.vida=max(0,a.vida-dano);
    cout<<nomes[i]<<" atingiu "<<nomes[alvo]<<" com "<<dano<<" de dano.\n";
    if(!a.vida){ a.estado="Eliminado"; cout<<nomes[alvo]<<" foi eliminado!\n"; }
    verificar();
}
void* rotina(void* arg){
    int i=*static_cast<int*>(arg);
    mt19937 rng(1234u+i+(automatico?0u:random_device{}()));
    if(automatico) recarregar(i);
    while(ativo(i)){
        if(i==0 && !automatico){
            { Guarda g(combate); painel(); cout<<"1/2 + alvo (ex: 2 3), 3 cura, 4 recarga, 0 sair > "<<flush; }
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
            dormir(pausa+(rng()%(pausa+1)));
        }
    }
    return nullptr;
}
int main(int argc,char** argv){
    automatico=argc>1 && string(argv[1])=="--demo";
    if(automatico) pausa=20;
    if(sem_init(&cristais,0,2)!=0) return 1;
    if(sem_init(&combate,0,1)!=0){ sem_destroy(&cristais); return 1; }
    array<pthread_t,4> threads{}; array<int,4> ids{0,1,2,3}; int criadas=0;
    for(int i=0;i<4;i++){
        if(pthread_create(&threads[i],nullptr,rotina,&ids[i])!=0){ Guarda g(combate); fim=true; desistiu=true; break; }
        ++criadas;
    }
    for(int i=0;i<criadas;i++) pthread_join(threads[i],nullptr);
    painel();
    if(desistiu) cout<<"Partida encerrada.\n";
    else if(vencedor>=0) cout<<"Vencedor: "<<nomes[vencedor]<<'\n';
    cout<<"Pico de cristais ocupados: "<<picoOcupacao<<"/2\n";
    assert(ocupados==0); int valor=-1; sem_getvalue(&cristais,&valor); assert(valor==2);
    sem_destroy(&combate); sem_destroy(&cristais);
    return criadas==4?0:1;
}
