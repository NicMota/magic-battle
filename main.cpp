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
#include <deque>
#include <sstream>
#include <iomanip>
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
int jogador=-1; // escolhido antes de criar as threads; imutavel durante a partida
constexpr int INTERVALO_BOTS=12000;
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
void painel(){ // chamada sob protecao do semaforo binario ou apos join
    if(!automatico && isatty(STDOUT_FILENO)) cout<<"\033[2J\033[H";
    cout<<"======= MAGIC BATTLE =======\n";
    for(int i=0;i<4;i++) cout<<i+1<<". "<<left<<setw(12)<<(nomes[i]+(i==jogador?" (voce)":""))<<" | HP ["<<string(magos[i].vida/10,'#')<<string(10-magos[i].vida/10,'.')<<"] "<<setw(3)<<magos[i].vida<<" | Mana "<<setw(2)<<magos[i].mana<<" | "<<magos[i].estado<<'\n';
    cout<<"\nCristais ocupados: "<<ocupados<<"/2\n\n--- Ultimos acontecimentos ---\n";
    for(const auto& msg:historico) cout<<msg<<'\n';
    if(!automatico && !fim && jogador>=0 && magos[jogador].vida>0)
        cout<<"\n1 + alvo: bola de fogo (15 mana / 20 dano)\n2 + alvo: raio (25 mana / 35 dano)\n3: cura (10 mana) | 4: recarga | 5: atualizar | 0: sair\nEscolha o numero de um adversario na lista.\nSua acao > "<<flush;
}
void recarregar(int i){
    { Guarda g(combate); if(fim || !magos[i].vida) return; magos[i].estado="Aguardando cristal"; registrar(nomes[i]+" solicita cristal."); }
    // Nunca esperar pelo cristal mantendo o semaforo de combate.
    esperar(cristais);
    {
        Guarda g(combate);
        if(fim || !magos[i].vida){ sem_post(&cristais); return; }
        ++ocupados; picoOcupacao=max(picoOcupacao,ocupados); assert(ocupados<=2);
        magos[i].estado="Recarregando";
        registrar(nomes[i]+" adquiriu cristal ("+to_string(ocupados)+"/2).");
    }
    dormir(3*pausa);
    {
        Guarda g(combate);
        if(!fim && magos[i].vida){ magos[i].mana=min(50,magos[i].mana+30); magos[i].estado="Em combate"; }
        --ocupados;
        registrar(nomes[i]+" liberou cristal ("+to_string(ocupados)+"/2).");
        sem_post(&cristais);
    }
}
void agir(int i,int acao,int alvo){
    if(acao==4){ recarregar(i); return; }
    Guarda g(combate); // regiao critica
    if(fim || !magos[i].vida) return;
    auto& m=magos[i];
    if(acao==3){ if(m.mana<10 || m.vida==100){ if(i==jogador) registrar("Cura indisponivel: mana insuficiente ou vida cheia."); return; } m.mana-=10; m.vida=min(100,m.vida+20); registrar(nomes[i]+" se curou."); return; }
    if(acao!=1 && acao!=2) return;
    if(alvo<0 || alvo>=4 || alvo==i || !magos[alvo].vida){ if(i==jogador) registrar("Alvo invalido ou eliminado."); return; }
    int custo=acao==1?15:25, dano=acao==1?20:35;
    if(m.mana<custo){ if(i==jogador) registrar("Mana insuficiente! Use 4 para recarregar."); return; }
    m.mana-=custo;
    auto& a=magos[alvo]; a.vida=max(0,a.vida-dano);
    registrar(nomes[i]+" atingiu "+nomes[alvo]+" com "+to_string(dano)+" de dano.");
    if(!a.vida){ a.estado="Eliminado"; registrar(nomes[alvo]+" foi eliminado!"); }
    verificar();
}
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
int main(int argc,char** argv){
    automatico=argc>1 && string(argv[1])=="--demo";
    if(automatico) pausa=20;
    else {
        cout<<"======= MAGIC BATTLE =======\nEscolha seu mago:\n";
        for(int i=0;i<4;i++) cout<<i+1<<". "<<nomes[i]<<'\n';
        string linha;
        while(jogador<0){
            cout<<"Mago (1-4), 0 para sair > "<<flush;
            if(!getline(cin,linha)) return 0;
            istringstream entrada(linha); int escolha; char extra;
            if(!(entrada>>escolha) || (entrada>>extra) || escolha<0 || escolha>4){ cout<<"Opcao invalida.\n"; continue; }
            if(escolha==0) return 0;
            jogador=escolha-1;
        }
        cout<<"Voce controla "<<nomes[jogador]<<"!\n";
    }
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
