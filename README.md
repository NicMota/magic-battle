# Magic Battle — Batalha de Magos

Trabalho de Sistemas Operacionais | C++17, POSIX Threads e semáforos.

## Manual: instalação

Linux ou Windows via WSL (Ubuntu). Não há bibliotecas gráficas externas. Instale o compilador e Make:
- Ubuntu/Debian: `sudo apt install build-essential`
- Arch Linux: `sudo pacman -S --needed base-devel`

```bash
git clone https://github.com/NicMota/magic-battle.git
cd magic-battle
make
./magic-battle
```

Alternativa sem Make: `g++ -std=c++17 -pthread -Iinclude src/*.cpp -o magic-battle`.

## Como jogar

Antes de começar, escolha qual mago controlar: nic (1), fefabiano (2), juam (3) ou neves (4). Os outros três serão controlados pelo computador. O painel identifica seu mago com `(voce)`. Os números dos alvos permanecem os mesmos, independentemente da escolha. Cada mago começa com 100 de vida e 50 de mana. O último vivo vence; se você morrer, a batalha continua automaticamente. Digite a ação e, quando necessário, o número do alvo, seguido de Enter.

| Comando | Efeito |
|---|---|
| `1 2` | Bola de fogo em fefabiano (se for adversário): 20 de dano, 15 de mana |
| `2 3` | Raio mágico em juam (se for adversário): 35 de dano, 25 de mana |
| `3` | Cura 20 de vida, custa 10 de mana |
| `4` | Recupera 30 de mana (máximo 50), usa um cristal por 3 segundos |
| `5` | Atualiza o painel sem gastar mana |
| `0` | Encerra a partida enquanto o jogador está no menu |

Os adversários começam após aproximadamente 12–17 segundos e agem a cada 12–16 segundos após concluir a ação anterior. O painel é atualizado a cada comando (use 5 para consultar o estado atual); os eventos são armazenados em um histórico de até seis mensagens, protegido pelo semáforo binário, sem interromper a digitação. A recarga ocupa um dos dois cristais. Se ambos estiverem ocupados, o mago aguarda. Durante a espera ou recarga ele pode ser atacado. O painel mostra vida, mana, estado e ocupação dos cristais.

## Organização do projeto

| Arquivo | Responsabilidade |
|---|---|
| `src/main.cpp` | Inicialização e encerramento |
| `src/estado.cpp` | Estado compartilhado, histórico e vitória |
| `src/combate.cpp` | Ataques, cura e disputa por cristais |
| `src/threads.cpp` | Criação, execução e junção das threads |
| `src/sincronizacao.cpp` | Semáforos POSIX e classe Guarda |
| `src/interface.cpp` | Seleção de mago e painel do terminal |
| `include/*.hpp` | Declarações dos módulos |
| `Makefile` | Compilação e demonstração |

## Threads e semáforos

`src/main.cpp` coordena a partida. `executarThreads()`, em `src/threads.cpp`, cria quatro threads com `pthread_create`, passando um ID distinto a cada uma. A função `rotina()` executa o comportamento de cada mago; o jogador lê comandos e os demais escolhem ações automaticamente. A thread principal espera todas com `pthread_join` antes de destruir os semáforos.

- **Cristais:** semáforo contador inicializado com 2 por `sem_init(&cristais, 0, 2)`. Em `recarregar()`, `sem_wait` reserva um cristal e `sem_post` devolve a permissão. Uma terceira solicitação espera até haver capacidade. O semáforo não garante ordem FIFO.
- **Combate:** semáforo binário inicializado com 1. A classe `Guarda` adquire com `sem_wait` no construtor e libera com `sem_post` no destrutor, inclusive em retornos antecipados. Protege vida, mana, estados, encerramento, mensagens e contadores compartilhados. `agir()` valida e altera o estado na mesma região crítica, evitando perda de atualizações simultâneas.
- `recarregar()` não mantém `combate` enquanto aguarda um cristal ou dorme. Assim, outros magos continuam atacando e liberando recursos. Se o mago morrer enquanto aguarda, a permissão adquirida é devolvida sem recarregar. Não há espera circular entre os dois semáforos.
- `verificar()` determina o vencedor dentro da região crítica. `ativo()` consulta o encerramento sob proteção. O acesso final ao estado ocorre após todos os joins. `poll()` permite verificar periodicamente se a batalha terminou enquanto se aguarda entrada no terminal.

## Teste e demonstração

`make test` executa uma partida automática acelerada (`./magic-battle --demo`). Os quatro magos começam solicitando cristais e depois combatem. O programa verifica com `assert` que nunca há mais de dois cristais ocupados e que ambos são devolvidos ao final. O modo automático usa tempos reduzidos e não usa cura.

## Sugestão para o vídeo

1. Mostrar compilação e partida interativa; atacar, curar e recarregar.
2. Executar `make test` e mostrar a disputa pelos cristais e o vencedor.
3. Mostrar `executarThreads()` e `rotina()` em `src/threads.cpp`, `recarregar()` e `agir()` em `src/combate.cpp` e `Guarda` em `src/sincronizacao.cpp`.
4. Explicar semáforo contador, semáforo binário, região crítica e encerramento com join. Dividir as falas entre todos os integrantes.
