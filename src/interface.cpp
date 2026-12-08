#include "interface.hpp"
#include "estado.hpp"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <unistd.h>
using namespace std;

void painel(){ // chamada sob protecao do semaforo binario ou apos join
    if(!automatico && isatty(STDOUT_FILENO)) cout<<"\033[2J\033[H";
    cout<<"======= MAGIC BATTLE =======\n";
    for(int i=0;i<4;i++) cout<<i+1<<". "<<left<<setw(12)<<(nomes[i]+(i==jogador?" (voce)":""))<<" | HP ["<<string(magos[i].vida/10,'#')<<string(10-magos[i].vida/10,'.')<<"] "<<setw(3)<<magos[i].vida<<" | Mana "<<setw(2)<<magos[i].mana<<" | "<<magos[i].estado<<'\n';
    cout<<"\nCristais ocupados: "<<ocupados<<"/2\n\n--- Ultimos acontecimentos ---\n";
    for(const auto& msg:historico) cout<<msg<<'\n';
    if(!automatico && !fim && jogador>=0 && magos[jogador].vida>0)
        cout<<"\n1 + alvo: bola de fogo (15 mana / 20 dano)\n2 + alvo: raio (25 mana / 35 dano)\n3: cura (10 mana) | 4: recarga | 5: atualizar | 0: sair\nEscolha o numero de um adversario na lista.\nSua acao > "<<flush;
}
bool escolherMago(){
        cout<<"======= MAGIC BATTLE =======\nEscolha seu mago:\n";
        for(int i=0;i<4;i++) cout<<i+1<<". "<<nomes[i]<<'\n';
        string linha;
        while(jogador<0){
            cout<<"Mago (1-4), 0 para sair > "<<flush;
            if(!getline(cin,linha)) return false;
            istringstream entrada(linha); int escolha; char extra;
            if(!(entrada>>escolha) || (entrada>>extra) || escolha<0 || escolha>4){ cout<<"Opcao invalida.\n"; continue; }
            if(escolha==0) return false;
            jogador=escolha-1;
        }
        cout<<"Voce controla "<<nomes[jogador]<<"!\n";
    return true;
}
