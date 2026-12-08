#include "combate.hpp"
#include "estado.hpp"
#include "sincronizacao.hpp"
#include <algorithm>
#include <cassert>
using namespace std;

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
