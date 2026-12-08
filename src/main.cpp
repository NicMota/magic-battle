#include "estado.hpp"
#include "interface.hpp"
#include "sincronizacao.hpp"
#include "threads.hpp"
#include <iostream>
#include <string>
#include <cassert>
using namespace std;

int main(int argc,char** argv){
    automatico=argc>1 && string(argv[1])=="--demo";
    if(automatico) pausa=20;
    else if(!escolherMago()) return 0;

    if(!iniciarSemaforos()){
        cerr<<"Erro ao inicializar semaforos.\n";
        return 1;
    }
    bool sucesso=executarThreads();
    painel();
    if(desistiu) cout<<"Partida encerrada.\n";
    else if(vencedor>=0) cout<<"Vencedor: "<<nomes[vencedor]<<'\n';
    cout<<"Pico de cristais ocupados: "<<picoOcupacao<<"/2\n";
    assert(ocupados==0);
    finalizarSemaforos();
    return sucesso?0:1;
}
