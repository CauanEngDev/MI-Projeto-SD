# Console Digital Dedicado: Pac-Man sobre Coprocessador Gráfico em FPGA

**MI – Sistemas Digitais · UEFS · Problema 3 (PBL03) · 2026.2**

Jogo Pac-Man em linguagem C, executado no processador ARM (HPS) da DE1-SoC sob Linux, que desenha toda a cena por meio de um driver em Assembly ARM e do coprocessador gráfico programável implementado na FPGA (Problemas 1 e 2). A saída é VGA e o controle é feito por teclado, mouse e acelerômetro.

> O relatório técnico do coprocessador (Problema 2: ISA, datapath, motores de background/sprites/polígonos, simulações e síntese) foi mantido em [`docs/README_Problema2.md`](docs/README.md). Este documento trata do Problema 3 e referencia o anterior quando necessário.

## Sumário

1. [Visão geral](#1-visão-geral)
2. [Levantamento de requisitos](#2-levantamento-de-requisitos)
   - 2.1 [Requisitos funcionais](#21-requisitos-funcionais)
   - 2.2 [Requisitos não funcionais](#22-requisitos-não-funcionais)
3. [Arquitetura de software e decisões de projeto](#3-arquitetura-de-software-e-decisões-de-projeto)
   - 3.1 [Módulos](#31-módulos)
   - 3.2 [Decisões de projeto e justificativas](#32-decisões-de-projeto-e-justificativas)
4. [Protocolo de comunicação driver ↔ coprocessador](#4-protocolo-de-comunicação-driver--coprocessador)
   - 4.1 [Mapeamento de memória](#41-mapeamento-de-memória)
   - 4.2 [Registradores](#42-registradores)
   - 4.3 [Envio de dados (HPS → FPGA)](#43-envio-de-dados-hps--fpga)
   - 4.4 [Leitura de dados (FPGA → HPS)](#44-leitura-de-dados-fpga--hps)
   - 4.5 [Sincronização](#45-sincronização)
   - 4.6 [API do driver em Assembly ARM](#46-api-do-driver-em-assembly-arm)
     - 4.6.1 [Como ocorre a comunicação com o coprocessador](#461-como-ocorre-a-comunicação-com-o-coprocessador)
     - 4.6.2 [Decisões tomadas na construção da API](#462-decisões-tomadas-na-construção-da-api)
     - 4.6.3 [Referência das funções](#463-referência-das-funções)
5. [O jogo](#5-o-jogo)
   - 5.1 [Máquina de estados](#51-máquina-de-estados)
   - 5.2 [Lógica](#52-lógica)
   - 5.3 [Controles](#53-controles)
   - 5.4 [Renderização (`game_render.c`)](#54-renderização-game_renderc)
   - 5.5 [Ciclo de um quadro](#55-ciclo-de-um-quadro)
6. [Especificação do hardware e do ambiente](#6-especificação-do-hardware-e-do-ambiente)
7. [Instalação, compilação e execução](#7-instalação-compilação-e-execução)
8. [Testes e scripts de automação](#8-testes-e-scripts-de-automação)
   - 8.1 [Ferramentas](#81-ferramentas)
   - 8.2 [Cenários de teste](#82-cenários-de-teste)
9. [Resultados e demonstração em hardware](#9-resultados-e-demonstração-em-hardware)
10. [Análise de desempenho](#10-análise-de-desempenho)
11. [Funcionalidades não atendidas e limitações](#11-funcionalidades-não-atendidas-e-limitações)
12. [Estrutura do repositório](#12-estrutura-do-repositório)
13. [Equipe e referências](#13-equipe-e-referências)

---

## 1. Visão geral

O projeto usa uma arquitetura heterogênea:

- O **HPS** (ARM Cortex-A9) executa o software em C: partida, movimentação dos personagens, tratamento das entradas e preparação dos comandos gráficos.
- A **FPGA** recebe os comandos, interpreta as instruções da ISA do coprocessador e renderiza a imagem localmente, gerando o sinal VGA continuamente.

O HPS **não envia imagens**: envia instruções e parâmetros gráficos. O coprocessador usa suas próprias memórias, motores gráficos e framebuffer.

```
┌──────────────────────────────┐
│ Aplicação do jogo (C)        │  lógica, máquina de estados, entradas, composição da cena
├──────────────────────────────┤
│ API do coprocessador         │  cop_api.h (declaração) + api.S (Assembly ARM)
│ Driver (Assembly ARM)        │  MMIO, codificação da ISA, sincronização, erros
├──────────────────────────────┤
│ Ponte H2F Lightweight        │  Avalon-MM, base física 0xFF200000
├──────────────────────────────┤
│ Coprocessador gráfico (FPGA) │  FIFO → busca passiva → controle → motores → framebuffer → VGA
└──────────────────────────────┘
```

Restrições do enunciado respeitadas: a aplicação não acessa registradores do coprocessador diretamente, não desenha pixels na CPU e não usa bibliotecas gráficas de terceiros.

## 2. Levantamento de requisitos

### 2.1 Requisitos funcionais

| ID | Requisito | Onde é atendido |
|----|-----------|-----------------|
| RF01 | Tela de abertura e menu inicial | `game_app.c`, `game_render.c` |
| RF02 | Partida com pontuação e progressão de dificuldade | `pac_game.c`, `levels.c` |
| RF03 | Movimentação de objetos (Pac-Man e fantasmas) | `pac_core.c`, `ghost.c` |
| RF04 | Eliminação de itens/oponentes (pontos, energizers e fantasmas) | `pac_game.c`, `pac_core.c` (ver [seção 11](#11-funcionalidades-não-atendidas-e-limitações)) |
| RF05 | Pausa e reinício da partida | `game_app.c` |
| RF06 | Fim de jogo com exibição da pontuação final | `game_app.c`, `game_render.c` |
| RF07 | Controle por teclado e mouse USB | `input.c`, `pac_input.c` |
| RF08 | Leitura do acelerômetro da DE1-SoC (ADXL345) | `acel.c`, `pac_input.c` |
| RF09 | Cena composta por tiles, sprites e paletas via API do driver | `game_render.c`, `api.S` |
| RF10 | API do driver com: carga de recursos, comandos de desenho, controle de quadro e consulta de status | `cop_api.h`, `api.S` |
| RF11 | Tratamento de sincronização e de comandos inválidos pelo driver | `api.S` |

### 2.2 Requisitos não funcionais

| ID | Requisito | Verificação |
|----|-----------|-------------|
| RNF01 | Lógica a pelo menos 30 atualizações/s | [Seção 10](#10-análise-de-desempenho) |
| RNF02 | Resposta a comandos de entrada em no máximo 100 ms | [Seção 10](#10-análise-de-desempenho) |
| RNF03 | Imagem estável, sem perda de sincronismo | Double buffering com troca no VBlank; [seção 9](#9-resultados-e-demonstração-em-hardware) |
| RNF04 | Execução no HPS sob Linux | [Seção 7](#7-instalação-compilação-e-execução) |
| RNF05 | Acesso ao coprocessador exclusivamente via driver (MMIO) | Arquitetura em camadas ([seção 3](#3-arquitetura-de-software-e-decisões-de-projeto)) |
| RNF06 | Sem bibliotecas gráficas de terceiros nem desenho por pixel na CPU | Arquitetura em camadas |
| RNF07 | Compatibilidade com a ISA do Problema 2 | Nenhuma instrução nova foi criada; ver `docs/README_Problema2.md` |
| RNF08 | Fluxo de compilação e instruções de reprodução documentados | [Seção 7](#7-instalação-compilação-e-execução) |
| RNF09 | API documentada (funções, parâmetros, retornos, restrições) | [Seção 4.6](#46-api-do-driver-em-assembly-arm) |

## 3. Arquitetura de software e decisões de projeto

### 3.1 Módulos

| Arquivo | Responsabilidade |
|---------|------------------|
| `pac_main.c` | Inicialização geral, argumentos de linha de comando e encerramento |
| `game_app.c` | Laço principal e controle das telas (menu, partida, pausa, fim) |
| `pac_game.c` | Regras e estados da partida (`pg_t`, `pg_step()`) |
| `pac_core.c` | Movimentação do Pac-Man, coleta de itens, túneis |
| `ghost.c` | Comportamento dos quatro fantasmas |
| `levels.c` | Parâmetros de dificuldade por fase |
| `pac_input.c` | Interpretação das entradas e direção desejada |
| `input.c` | Leitura de teclado e mouse via evdev |
| `acel.c` | Acelerômetro ADXL345 via I2C |
| `game_render.c` | Estado do jogo → comandos gráficos |
| `pac_assets_data.c` / `pac_assets.h` | Recursos gráficos gerados (paleta, tiles, sprites) |
| `maze.c` | Representação lógica do labirinto |
| `perf.c` | Medição de desempenho |
| `asm/api.S` | Driver em Assembly ARM |
| `cop_api.h` | Declaração da API e constantes |

`pac_app.c` e `pac_render.c` pertencem a uma implementação anterior (marco 1) e não fazem parte do executável atual.

### 3.2 Decisões de projeto e justificativas

| Decisão | Justificativa |
|---------|---------------|
| Driver em Assembly ARM com interface C (`cop_api.h`) | Exigência do enunciado; o Assembly controla diretamente os acessos MMIO e a convenção de chamadas EABI permite uso direto pela aplicação em C. |
| Comunicação por FIFO de comandos (busca passiva) | O HPS apenas enfileira instruções e o coprocessador as consome no seu ritmo, preservando a ordem dos comandos. |
| Instruções de 32 bits de tamanho fixo, com operandos carregados antes em registradores (PASS, LSL, ADD) | Mantém o formato único da ISA mesmo quando uma operação precisa de vários parâmetros. |
| Verificação de `FULL` por software antes de cada escrita | O escravo Avalon não usa `waitrequest`; escrever com a FIFO cheia descartaria a palavra e ativaria `OVERFLOW`. |
| Validação de faixa na API, retornando `-3` sem enviar nada | Impede que parâmetros inválidos cheguem ao hardware e causem erro de execução. |
| Double buffering com `HALT` e sincronização por `FRAME_COUNT` | Evita tearing e permite ao software saber quando um quadro foi apresentado. |
| Atualização diferencial do mapa de tiles e dos sprites | Reduz o número de instruções enviadas pela ponte. O quadro é sempre redesenhado por completo (`DRAW_BG`, `DRAW_SPRITES`), pois o banco de trás guarda uma imagem anterior. |
| Lógica separada da renderização | `pg_step()` não conhece o hardware; |
| Teclado e mouse via evdev (`/dev/input/eventN`) | Interface padrão do Linux, não bloqueante, sem bibliotecas de terceiros. |
| Passos de lógica recuperados pelo `FRAME_COUNT` (`GAME_MAX_CATCHUP = 4`) | Mantém a lógica sincronizada com o vídeo e recupera atrasos sem congelar o jogo. |
| Recursos gráficos gerados por script (`gen_pac_assets.py`) a partir de `assets/maze.txt` | Permite alterar o labirinto e a arte sem editar arrays de pixels manualmente. |

## 4. Protocolo de comunicação driver ↔ coprocessador

### 4.1 Mapeamento de memória

| Elemento | Valor |
|----------|-------|
| Base física da ponte H2F Lightweight | `0xFF200000` |
| Tamanho do mapeamento | `0x00200000` (2 MB) |
| Base do coprocessador na ponte | `AVALON_CMD_SLAVE_0_BASE` (`0x0`, 16 bytes) |
| Largura dos dados | 32 bits |
| Identificador do coprocessador | `0xC0DE0001` |

### 4.2 Registradores

| Offset | Registrador | Acesso | Função |
|--------|-------------|--------|--------|
| `0x00` | `CMD` | Escrita | Recebe instruções de 32 bits e as coloca na FIFO |
| `0x04` | `STATUS` | Leitura | Estado da FIFO, da execução e do vídeo |
| `0x08` | `CTRL` | Escrita | Reset por software e limpeza de flags |
| `0x0C` | `ID` | Leitura | Identificador do coprocessador |

**`STATUS`**

| Bit | Nome | Significado |
|-----|------|-------------|
| 0 | `FULL` | FIFO cheia |
| 1 | `EMPTY` | FIFO vazia |
| 2 | `RUNNING` | Unidade de busca não está parada em `HALT` |
| 3 | `WAITING` | Instrução enviada ao motor, aguardando conclusão |
| 4 | `VBLANK` | Vídeo em apagamento vertical |
| 5 | `ERROR` | Erro de execução ou comando rejeitado |
| 6 | `OVERFLOW` | Escrita em `CMD` descartada |
| 7 | `INIT_BUSY` | Memórias de camadas ainda em inicialização |
| 8 | `PLL_LOCKED` | PLL do vídeo estabilizada |
| 9–15 | — | Reservados |
| 16–31 | `FRAME_COUNT` | Contador de trocas de buffer (16 bits, volta a 0 após 65535) |

**`CTRL`:** bit 0 = `SOFT_RESET` (reinicia coprocessador, FIFO, unidade de busca, contador de quadros e flags; o reset fica ativo por 4 ciclos, `RESET_CICLOS = 4`); bit 1 = `CLEAR_FLAGS` (limpa `OVERFLOW`).

### 4.3 Envio de dados (HPS → FPGA)

```
Aplicação (C) → cop_api.h → api.S (codifica a ISA e executa MMIO)
  → ponte H2F LW / Avalon-MM → avalon_cmd_slave (cmd_wr, cmd_data)
  → FIFO de comandos → busca passiva → unidade de controle → motores
```

**Formatos de instrução**

- **Formato A** (ULA): opcode, indicador de imediato, registrador destino, registrador origem e imediato.
- **Formato G** (gráficas): `SET_PALETTE`, `SET_SPRITE_POS`, `SET_SPRITE_ATTR`, `SET_TILEMAP`, `WRITE_SPRITE_DATA`, `WRITE_TILE_DATA` e `SCROLL_BG`. Os operandos ficam antes nos registradores `Ra` e `Rb` do coprocessador.
- **Sem operandos:** `DRAW_BG`, `DRAW_SPRITES`, `WAIT_VBLANK`, `HALT`.
- **Rasterização** (`DRAW_RECT`, `DRAW_TRI`): parâmetros nos registradores 37 a 43 (vértices e cor).

Uma chamada em C pode gerar várias palavras na FIFO. Por exemplo, `cop_set_sprite_pos()` carrega X e Y nos registradores e depois emite `SET_SPRITE_POS`.

**`cop_push()`:** lê `STATUS`; se `FULL = 0`, escreve em `CMD`; caso contrário continua consultando até `POLL_TIMEOUT` (`0x00200000`) e retorna `-1`.

**Execução na FPGA:** a FIFO opera em modo show-ahead. Instruções de um ciclo são executadas e removidas no mesmo ciclo. Instruções bloqueantes (`DRAW_RECT`, `DRAW_TRI`, `DRAW_BG`, `DRAW_SPRITES`) permanecem na cabeça da fila até o motor sinalizar `engine_done`, preservando a ordem. `HALT` e `WAIT_VBLANK` sincronizam o fim do quadro com o VBlank.

### 4.4 Leitura de dados (FPGA → HPS)

| Função | Comportamento |
|--------|---------------|
| `cop_status()` | Lê os 32 bits de `STATUS` |
| `cop_has_error()` | Máscara de `ERROR` e `OVERFLOW`; diferente de zero se qualquer um estiver ativo. `ERROR` exige reinicialização |
| `cop_wait_idle()` | Retorna sucesso apenas com `EMPTY = 1` e `WAITING = 0`; `-1` em timeout |
| `cop_init()` | Confere `ID = 0xC0DE0001`, aplica `SOFT_RESET` e aguarda `PLL_LOCKED` e fim de `INIT_BUSY` |
| `cop_frame_count()` | `STATUS >> 16` |
| `cop_wait_frame()` | Consulta `STATUS` até `FRAME_COUNT` mudar |

Na interface Avalon (`avalon_cmd_slave.v`) a leitura usa um registrador `readdata` com latência fixa de 1 ciclo (`readLatency = 1`): `STATUS` e `ID` retornam seus valores; `CMD` e `CTRL` retornam zero.

**Limitação:** não há leitura de pixels do framebuffer, de atributos de sprites nem do estado interno da partida. O fluxo de dados gráficos é unidirecional; a FPGA devolve apenas controle e sincronização.

### 4.5 Sincronização

1. O driver envia todos os comandos do quadro (tilemap, paleta, `DRAW_BG`, sprites, `DRAW_SPRITES`).
2. `cop_present()` envia `HALT` e chama `cop_wait_frame()`.
3. A unidade de busca para no `HALT` e espera a próxima borda de subida de `VBLANK`.
4. No VBlank o hardware remove o `HALT`, gera `frame_swap`, troca os bancos do framebuffer, incrementa `FRAME_COUNT` e retoma os comandos do quadro seguinte.

O quadro só é considerado concluído quando o contador muda.

**Timeouts:** todas as esperas têm limite de tentativas (PLL não travada, VBlank ausente, FIFO cheia, motor sem concluir, contador parado). `cop_present()` devolve `0xFFFFFFFF` em timeout.

### 4.6 API do driver em Assembly ARM

A API é declarada em [`driver/include/cop_api.h`](driver/include/cop_api.h) e implementada em [`driver/src/asm/api.S`](driver/src/asm/api.S), em Assembly ARM de 32 bits para o Cortex-A9, seguindo a convenção de chamadas Linux EABI. Para a aplicação em C, cada função é uma chamada comum: o primeiro argumento é sempre o ponteiro devolvido por `hps_open()`, e o retorno indica sucesso ou o tipo de falha.

#### 4.6.1 Como ocorre a comunicação com o coprocessador

A comunicação começa em `hps_open()`. Ela abre `/dev/mem` com `O_RDWR | O_SYNC` e usa a chamada de sistema `mmap2` para mapear 2 MB da região física `0xFF200000`, onde fica a ponte Lightweight HPS-to-FPGA. As chamadas de sistema são feitas diretamente por `SVC #0`, com o número em `R7` e os argumentos em `R0` a `R5`. Como `mmap2` conta o deslocamento em páginas de 4 KB, o valor passado é `0xFF200`. O descritor é fechado logo após o mapeamento, pois a região continua válida, e `hps_close()` só precisa de `munmap`. A partir daí, o coprocessador passa a ser uma pequena região de memória: os quatro registradores `CMD`, `STATUS`, `CTRL` e `ID` ficam em endereços fixos a partir da base devolvida, e todo acesso a eles é uma leitura ou escrita de 32 bits alinhada. Como o mapeamento foi aberto com `O_SYNC`, a região não é cacheável e os acessos chegam à FPGA na mesma ordem em que aparecem no código, o que é essencial para preservar a ordem dos comandos.

Em seguida, `cop_init()` prepara o hardware. Ela lê o registrador `ID` e compara com `0xC0DE0001`, para garantir que o bitstream carregado é o do coprocessador. Depois escreve `SOFT_RESET` em `CTRL`, o que reinicia a FIFO, a unidade de busca, o banco de registradores e os motores, e zera `FRAME_COUNT`, `OVERFLOW` e `ERROR`. Por fim, consulta `STATUS` repetidamente até que `PLL_LOCKED` esteja em 1 e `INIT_BUSY` em 0, isto é, até que o vídeo esteja estável e as memórias de camadas tenham sido zeradas.

Com o hardware pronto, o envio de comandos acontece por `cop_push()`, a única rotina que escreve em `CMD`. Ela lê `STATUS` e só escreve a palavra de 32 bits quando o bit `FULL` está em 0. Se a fila continuar cheia, repete a leitura até esgotar o limite de tentativas (`POLL_TIMEOUT`, da ordem de 1 a 2 segundos, já que cada leitura pela ponte leva cerca de 1 µs) e devolve `-1`. Essa verificação é feita por software porque o escravo Avalon não usa `waitrequest`: uma escrita com a fila cheia seria descartada em silêncio e apenas levantaria a flag `OVERFLOW`.

As demais funções da API são construtores de instrução. O coprocessador não recebe operandos dentro da instrução: nas operações gráficas do formato G (`SET_SPRITE_POS`, `SET_TILEMAP`, `SET_PALETTE`, `WRITE_TILE_DATA` e outras), os valores precisam estar antes nos registradores `Ra` e `Rb` do banco de registradores do coprocessador, e as primitivas `DRAW_RECT` e `DRAW_TRI` leem seus vértices e sua cor dos registradores dedicados 37 a 43. Por isso, cada chamada em C se transforma em uma pequena sequência de palavras. Por exemplo, `cop_set_sprite_pos()` primeiro carrega X e Y em dois registradores de rascunho, usando instruções `PASS`, `LSL` e `ADD` do formato A, e só depois envia a instrução `SET_SPRITE_POS`, que aponta para esses registradores. Como a ULA é combinacional e escreve o resultado no mesmo ciclo em que a instrução sai da fila, a instrução seguinte já enxerga o valor carregado, sem necessidade de esperas intermediárias.

O imediato do formato A tem apenas 12 bits (0 a 4095), então a rotina `load_imm` escolhe a sequência conforme o tamanho do valor: um `PASS` para valores de até 12 bits, `PASS`, `LSL 12` e `ADD` para valores de até 24 bits, e cinco palavras para valores de 32 bits. As palavras são montadas por três auxiliares: `emit_alu_imm` (formato A, com opcode, indicador de imediato, registradores e imediato), `emit_g` (formato G, com opcode e índices de `Ra` e `Rb`) e `emit_n` (instruções sem operandos, como `DRAW_BG`, `DRAW_SPRITES` e `HALT`). Todas terminam em `cop_push()`, de modo que cada palavra respeita a capacidade da fila.

Depois que as palavras entram na FIFO, o HPS não participa mais da execução. A unidade de busca passiva consome as instruções na ordem, executa as de um ciclo imediatamente e mantém as bloqueantes (`DRAW_BG`, `DRAW_SPRITES`, `DRAW_RECT`, `DRAW_TRI`) na cabeça da fila até o motor correspondente sinalizar que terminou. O driver só volta a olhar o hardware para sincronizar e verificar erros. Ao final do quadro, `cop_present()` envia `HALT` e chama `cop_wait_frame()`, que lê `STATUS` até o campo `FRAME_COUNT` (bits 31 a 16) mudar, o que indica que o VBlank chegou e os buffers foram trocados. `cop_has_error()` lê `STATUS` uma vez por quadro e testa `ERROR` e `OVERFLOW`. `cop_wait_idle()` aguarda `EMPTY = 1` e `WAITING = 0`, isto é, fila vazia e último motor concluído (se o último comando for `HALT`, isso só ocorre depois do próximo VBlank).

O caminho de dados é unidirecional. O HPS envia instruções e parâmetros, e o hardware devolve apenas `STATUS` e `ID`, sem leitura de pixels, de atributos de sprites ou do estado do jogo.

#### 4.6.2 Decisões tomadas na construção da API

| Decisão | Motivo |
|---------|--------|
| Implementar a API em Assembly ARM, com assinatura em C (`cop_api.h`) | Atende à exigência do enunciado. A convenção EABI permite que a aplicação em C chame as rotinas diretamente, e o Assembly dá controle exato sobre cada acesso à memória mapeada. |
| Fazer as chamadas de sistema (`open`, `mmap2`, `munmap`, `close`) diretamente por `SVC #0`, sem passar pela libc | Mantém `api.S` independente e dá visibilidade total do mapeamento da ponte. |
| Abrir `/dev/mem` com `O_SYNC` | A região fica não cacheável, de modo que leituras e escritas chegam ao hardware na ordem do código. |
| Fechar o descritor logo após o `mmap2` | O mapeamento permanece válido após o `close`, então `hps_close()` só precisa de `munmap`. |
| Receber a base da ponte como primeiro argumento de todas as funções | O driver não guarda estado global sobre o mapeamento, o que facilita testes e deixa o fluxo explícito. |
| Verificar `FULL` em software dentro de `cop_push()` | O escravo Avalon não usa `waitrequest`, e uma escrita com a fila cheia seria perdida. |
| Concentrar toda escrita em `CMD` em uma única rotina (`cop_push`) | Garante que nenhuma instrução ignore o controle de fila e simplifica o tratamento de timeout. |
| Manter instruções de tamanho fixo de 32 bits, com operandos carregados antes nos registradores do coprocessador | É o formato da ISA do Problema 2: o hardware não recebe operandos dentro da instrução. Evita criar novos formatos e mantém a compatibilidade. |
| Usar `PASS`, `LSL` e `ADD` para compor valores maiores que 12 bits (`load_imm`) | O imediato do formato A é de 12 bits, e a sequência mais curta possível é escolhida conforme o valor. |
| Aproveitar que a ULA é combinacional | O valor carregado fica visível na instrução seguinte, sem esperas ou NOPs entre o carregamento e o uso. |
| Separar três auxiliares de codificação (`emit_alu_imm`, `emit_g`, `emit_n`) e uma rotina de carga (`load_imm`) | Cada formato da ISA é montado em um só lugar, e as funções públicas se reduzem a combinar essas peças. |
| Validar os argumentos antes de enviar qualquer palavra e retornar `-3` | Parâmetros fora da faixa (por exemplo X ≥ 320 ou Y ≥ 240) fariam o hardware ativar `ERROR`, que só é limpo com reset. Validando antes, a fila nunca recebe uma sequência parcial. |
| Usar códigos de retorno distintos (`0`, `-1`, `-2`, `-3`) e `0xFFFFFFFF` em `cop_present()` | Permite à aplicação distinguir fila cheia, hardware ausente ou sem resposta, e argumento inválido. `0xFFFFFFFF` não colide com um contador de 16 bits. |
| Propagar o erro de `cop_push()` por macros (`CHK`, `LOADREG`, `LOADCONST`) | Uma falha no meio de uma sequência interrompe a função e devolve o erro, em vez de continuar enviando comandos. |
| Limitar todas as esperas por número de tentativas | O ARM nunca fica bloqueado se o vídeo, a PLL ou a fila deixarem de responder. |
| Tratar `ERROR` e `OVERFLOW` de formas diferentes | `OVERFLOW` é limpo por `cop_clear_flags()`. `ERROR` indica opcode inválido ou comando rejeitado e só sai com o `SOFT_RESET` feito por `cop_init()`. |
| Separar `cop_has_error()` (consulta, uma vez por quadro) de `cop_wait_idle()` e `cop_wait_frame()` (espera) | A aplicação decide quando bloquear e quando apenas verificar. |
| Fechar o quadro em `cop_present()` (`HALT` mais espera do `FRAME_COUNT`) e não dentro de cada função de desenho | A renderização fica separada da sincronização, e o laço principal controla o ritmo do jogo. |
| Funções públicas do núcleo como rotinas folha, usando apenas `R0` a `R3` e retornando com `BX LR` | Dispensa `PUSH` e `POP`. Os auxiliares internos mantêm a base em `R4` e preservam `R5` a `R11`. |
| Converter sprites 16×16 por uma função em C (`cop_sprite16_to_ram`) | O hardware monta cada sprite com quatro blocos 8×8 em ordem fixa, e a conversão da imagem linha a linha fica fora do Assembly. |

#### 4.6.3 Referência das funções

| Função | Parâmetros | Retorno e restrições |
|--------|------------|----------------------|
| `hps_open()` | — | Ponteiro virtual da ponte ou `NULL`. Abre `/dev/mem` (`O_RDWR\|O_SYNC`) e faz `mmap2` de 2 MB em `0xFF200000` |
| `hps_close(base)` | base | `munmap` |
| `cop_init(base)` | base | `0`, `-1`, `-2` |
| `cop_push(base, palavra)` | palavra de 32 bits | `0` ou `-1` (timeout) |
| `cop_status`, `cop_has_error`, `cop_clear_flags`, `cop_wait_idle` | base | Consulta e controle de `STATUS`/`CTRL` |
| `cop_frame_count`, `cop_wait_frame(base, anterior)` | base, contador anterior | Contador atual ou erro |
| `cop_set_palette(base, sel, indice, rgb)` / `cop_load_palette(...)` | `sel` 0..1 | Carga de paleta |
| `cop_write_tile_data(base, id, px64)` | `id` < 256 | Carga de padrão de tile |
| `cop_write_sprite_data(base, id, px256)` | `id` < 64 | Carga de padrão de sprite (use `cop_sprite16_to_ram`) |
| `cop_set_tilemap(base, pos, pattern)` | `pos` < 1200 | Atualiza uma posição do mapa |
| `cop_scroll_bg(base, x, y)` | `x` < 320, `y` < 240 | Deslocamento do fundo |
| `cop_set_sprite_pos(base, id, x, y)` | `id` < 32, `x` < 512, `y` < 256 | `-3` se fora da faixa |
| `cop_set_sprite_attr(base, id, attr)` | `id` < 32, `attr` < `0x8000` | Atributos (enable, prioridade, flips, paleta, padrão) |
| `cop_draw_bg`, `cop_draw_sprites` | base | Desenho do fundo e dos sprites |
| `cop_draw_rect`, `cop_draw_tri`, `cop_clear_screen` | coordenadas e cor | Primitivas; `cop_clear_screen` não cobre sprites |
| `cop_halt(base)` | base | Fim do conjunto de comandos do quadro |
| `cop_present(base, anterior)` | base, contador anterior | `HALT` + espera da troca; novo `FRAME_COUNT` ou `0xFFFFFFFF` |

Códigos de retorno: `0` = sucesso; `-1` = tempo esgotado (fila cheia ou hardware sem resposta); `-3` = argumento fora da faixa (nada é enviado). `cop_init()` devolve `0`, `-1` (ID incorreto) ou `-2` (PLL ou inicialização não concluídas). `cop_present()` e `cop_wait_frame()` devolvem o novo `FRAME_COUNT` ou `0xFFFFFFFF` em timeout.

Limites do hardware: tela 320×240; tiles 8×8; mapa de 40×30 (1200 posições, `pos = linha*40 + coluna`); 256 padrões de tile; sprites 16×16, até 32; 64 padrões de sprite; 2 paletas de 256 cores (RGB de 9 bits).

## 5. O jogo

### 5.1 Máquina de estados

**Telas** (`game_app.c`):

```
MENU --Enter/Espaço/clique--> PLAY --P--> PAUSE --P--> PLAY
PLAY --fim de jogo ou vitória--> OVER --Enter/Espaço/clique--> MENU
ESC: no MENU sai do programa; nas demais telas volta ao MENU
```

**Estados da partida** (`pac_game.h`): `READY` → `PLAYING` → `GHOST_EATEN` / `DYING` → `LEVEL_DONE` → `GAME_OVER` / `WON`.

### 5.2 Lógica

- **Pac-Man:** posição em pixels, velocidade em ponto fixo 8.8, curvas apenas nos centros dos tiles, coleta de pontos e energizers, túneis.
- **Fantasmas:** Blinky persegue diretamente; Pinky mira à frente do Pac-Man; Inky usa também a posição de Blinky; Clyde alterna entre perseguir e fugir conforme a distância. Modos Scatter, Chase, assustado (caminhos aleatórios) e retorno à casa quando capturados.
- **Fases** (`levels.c`): velocidades, duração dos energizers, tempos de Scatter/Chase e limites do Cruise Elroy, sem alterar o código de movimentação.

### 5.3 Controles

| Entrada | Ação |
|---------|------|
| Setas ou WASD | Cima, baixo, esquerda, direita |
| Enter / Espaço | Ação (iniciar, confirmar) |
| P | Pausa |
| ESC | Sair / voltar ao menu |
| Mouse | Movimento acumulado até um limiar; o eixo dominante define a direção. Clique = ação |
| Acelerômetro (`--tilt`) | Inclinação da placa, com limiares de ativação e desativação |

Com teclado e mouse simultâneos, o teclado tem prioridade; entre teclas, vale a pressionada mais recentemente.

### 5.4 Renderização (`game_render.c`)

- Tela lógica de 320×240 com mapa de 40×30 tiles; o labirinto ocupa as colunas 6 a 33 e as laterais mostram pontuação, fase, vidas e FPS.
- Sprites: 0 = Pac-Man, 1–4 = corpos dos fantasmas, 5–8 = olhos e rostos.
- Sequência por quadro: mapa desejado → envio apenas das posições alteradas → paleta (piscar dos energizers) → `DRAW_BG` → sprites alterados → `DRAW_SPRITES`. O `HALT` fica em `cop_present()`, chamado pelo laço principal.
- Carga inicial (`game_load_assets()`): paleta, padrões de tiles e sprites, atributos iniciais (todos desativados), deslocamento do cenário e mapa com tile vazio.

### 5.5 Ciclo de um quadro

1. `input_poll()` lê teclado e mouse; opcionalmente `acel_read()`.
2. `pac_input_dir()` determina a direção.
3. `pg_step()` atualiza a lógica (passos extras conforme `FRAME_COUNT`, até `GAME_MAX_CATCHUP = 4`).
4. `game_render_frame()` prepara os comandos.
5. `api.S` codifica e escreve em `CMD`, respeitando `FULL`.
6. A FPGA executa e atualiza o framebuffer de trás.
7. `cop_present()` envia `HALT` e espera a troca de buffers no VBlank.
8. O software verifica `ERROR`/`OVERFLOW`.

## 6. Especificação do hardware e do ambiente

| Item | Especificação |
|------|---------------|
| Placa | Terasic DE1-SoC (Cyclone V SoC) |
| Processador | ARM Cortex-A9 (HPS) |
| Sistema operacional | Linux embarcado |
| Compilador | GCC nativo na placa ou `arm-linux-gnueabihf-gcc` |
| Síntese | Quartus Prime; projeto `CoProcessador.qpf` |
| Vídeo | VGA, 320×240 lógicos |
| Entradas | Teclado e mouse USB; acelerômetro ADXL345 (I2C, endereço `0x53`, ±2 g, 100 Hz) |
| Ponte HPS–FPGA | H2F Lightweight, `0xFF200000` |

## 7. Instalação, compilação e execução

**1. Síntese e gravação da FPGA**

Abra `CoProcessador.qpf` no Quartus Prime, compile e grave `output_files/CoProcessador.sof` na placa (o bitstream já compilado está no repositório). Detalhes em `docs/README_Problema2.md`.

**2. Compilação do software** (na própria DE1-SoC ou em compilação cruzada)

```bash
cd driver
make                                  # compila 'estrelas' (demonstração) e 'pacman'
make CC=arm-linux-gnueabihf-gcc       # compilação cruzada
make assets                           # regenera os dados gráficos a partir de assets/maze.txt
make clean
```

**3. Execução** (requer permissão em `/dev/mem` e `/dev/input`, normalmente root)

```bash
sudo ./pacman                          # abre no menu
sudo ./pacman --start                  # vai direto à partida
sudo ./pacman --perf                   # grava o CSV de desempenho
sudo ./pacman --tilt [--flip-x] [--flip-y]   # habilita o acelerômetro
sudo ./pacman --kbd /dev/input/eventN --mouse /dev/input/eventM
sudo ./pacman --frames N               # encerra após N quadros
```

**Inicialização (`pac_main.c`):** `hps_open()` → `cop_init()` (ID, reset, PLL e memórias) → `game_load_assets()` → abertura de teclado, mouse e (opcional) ADXL345 → `perf_init()` → `game_app_run()`. No encerramento, fecha dispositivos e desfaz o mapeamento.

## 8. Testes e scripts de automação

### 8.1 Ferramentas

| Ferramenta | Função |
|------------|--------|
| `--perf` / `perf.c` | Mede FPS, passos de lógica, tempo de envio, espera do VBlank, latência de entrada e CPU; grava `pac_perf.csv` e imprime resumo com a checagem de 30 passos/s e 100 ms (P99) |
| `tb/` | Testbenches Verilog do coprocessador (Problema 2) |
| `gen_pac_assets.py` | Geração dos recursos gráficos |

### 8.2 Cenários de teste

| ID | Cenário | Procedimento | Resultado esperado |
|----|---------|--------------|--------------------|
| T1 | Inicialização (boot, driver e coprocessador) | Gravar `.sof`, executar `./pacman` | `hps_open()` e `cop_init()` retornam sucesso; menu na tela |
| T2 | Partida completa | Jogar até concluir a fase, coletando pontos e capturando fantasmas | Pontuação atualizada; itens removidos do mapa |
| T3 | Pausa | Pressionar `P` em partida e novamente `P` | Jogo congela e retoma sem perda de estado |
| T4 | Reinício | Voltar ao menu (`ESC`) e iniciar nova partida | Estado reiniciado |
| T5 | Fim de jogo | Perder todas as vidas | Tela de fim com pontuação final |
| T6 | Entradas simultâneas | Teclado, mouse e acelerômetro ao mesmo tempo | Teclado tem prioridade; sem travamentos |
| T7 | Comandos inválidos | Argumentos fora de faixa na API (sprite 32, X 320, tile 256) | Retorno `-3`; nada enviado; `STATUS` sem `ERROR` |
| T8 | Estabilidade de vídeo | Execução prolongada | Imagem estável, sem perda de sincronismo |
| T9 | Latência e taxa de atualização | `./pacman --perf` | Resumo e CSV (ver seção 10) |

## 9. Resultados e demonstração em hardware

O jogo foi executado na DE1-SoC com o coprocessador gravado na FPGA e o software rodando no HPS sob Linux, e **funciona completamente**: todas as funcionalidades previstas na seção 2 operam em hardware real, do menu inicial ao fim de jogo, sem depender de simulação.

**Inicialização e vídeo.** Ao executar `./pacman`, o driver mapeia a ponte Lightweight, confere o identificador `0xC0DE0001`, reinicia o coprocessador, aguarda a PLL e a inicialização das memórias e carrega paleta, tiles e sprites. O menu aparece na saída VGA e a imagem permanece estável durante toda a execução, sem tearing nem perda de sincronismo, graças ao double buffering com troca de bancos no VBlank. Nenhum timeout ou erro (`ERROR` ou `OVERFLOW`) foi sinalizado pelo coprocessador durante o uso normal.

**Partida.** O labirinto, os pontos, os energizers, o Pac-Man e os quatro fantasmas são exibidos corretamente. O Pac-Man se move de forma contínua e faz curvas nos cruzamentos, e os túneis laterais funcionam. A pontuação, a fase, as vidas e o FPS são atualizados nas laterais da tela. Os fantasmas seguem seus comportamentos de perseguição, dispersão, medo e retorno à casa. A coleta de pontos remove os itens do mapa, a captura de fantasmas com o efeito dos energizers é contabilizada, e a dificuldade aumenta a cada fase conforme os parâmetros de `levels.c`.

**Fluxo da aplicação.** Todas as telas e transições se comportam como especificado: o menu inicia a partida, `P` pausa e retoma sem perda de estado, `ESC` volta ao menu, e ao perder todas as vidas (ou vencer) a tela final exibe a pontuação e permite iniciar nova partida sem reiniciar o programa.

**Entradas.** Teclado e mouse controlam o jogo e o acelerômetro ADXL345 funciona como controle alternativo por inclinação (`--tilt`). Com mais de um dispositivo em uso ao mesmo tempo, o teclado tem prioridade e não há travamentos.

**Desempenho.** A medição em hardware (seção 10) confirma os requisitos não funcionais: a lógica roda a cerca de 59,5 atualizações por segundo, quase o dobro do mínimo de 30, e a latência de entrada fica em torno de 16,8 ms, muito abaixo do limite de 100 ms.

| Requisito | Resultado em hardware |
|-----------|-----------------------|
| Funcionamento completo do jogo (RF01 a RF06) | Atendido |
| Teclado, mouse e acelerômetro (RF07, RF08) | Atendido |
| Cena composta via API do driver (RF09 a RF11) | Atendido |
| ≥ 30 atualizações de lógica por segundo (RNF01) | ≈ 59,5 por segundo |
| Entrada com resposta em até 100 ms (RNF02) | ≈ 16,8 ms |
| Imagem estável (RNF03) | Atendido |

## 10. Análise de desempenho

Medições do arquivo `driver/pac_perf.csv`: 427 amostras (uma por segundo, ≈ 430 s de execução) em hardware.

| Métrica | Mínimo | Média | Máximo | Requisito |
|---------|--------|-------|--------|-----------|
| Quadros por segundo (vídeo) | 58,9 | 59,5 | 59,5 | — |
| Passos de lógica por segundo | 58,9 | 59,5 | 59,5 | ≥ 30 ✅ |
| Latência de entrada (ms), médias por segundo | 16,71 | 16,79 | 16,79 | ≤ 100 ✅ |
| Latência de entrada (ms), máximo por segundo | 16,79 | 16,80 | 17,03 | ≤ 100 ✅ |
| Tempo de envio dos comandos por quadro (ms) | 0,008 | 0,010 | 0,048 (pico) | — |
| Espera do VBlank em `cop_present` (ms) | 16,78 | 16,79 | 27,67 (pico) | — |
| CPU (processo) | 99,9 % | ≈ 99,9 % | 100 % | — |
| CPU excluindo a espera do VBlank | 0,1 % | 0,1 % | 0,1 % | — |

Latência medida em 141 segundos com eventos de entrada (3622 quadros com entrada).

**Interpretação**

- A lógica roda a ≈ 59,5 passos/s, quase o dobro do mínimo exigido, sincronizada com o vídeo (60 Hz nominal).
- A latência de entrada, de ≈ 16,8 ms, corresponde a um quadro de vídeo: o evento é lido no início do quadro e aparece na troca de buffers seguinte. Fica bem abaixo dos 100 ms.
- O uso de CPU de ≈ 100 % **não indica sobrecarga**: `cop_present()` espera o VBlank em espera ativa (polling de `STATUS`). Descontada essa espera, o custo real é de ≈ 0,1 %. O envio dos comandos leva ≈ 0,01 ms por quadro, de modo que o gargalo é o próprio período de varredura do vídeo.
- O pico de 27,67 ms de espera ocorreu uma vez, na primeira amostra (inicialização).

**Gargalos e limitações**

- A espera ativa mantém a CPU em 100 %; consome energia e disputa tempo com outros processos.
- A latência mínima é limitada a um quadro de vídeo pelo double buffering.
- A ponte Lightweight é lenta para grandes volumes; a atualização diferencial de tiles e sprites mitiga isso, mas a carga inicial de recursos envia muitas palavras.
- O driver depende do polling de `FULL` por software, pois o escravo Avalon não usa `waitrequest`.

**Melhorias possíveis**

- Trocar a espera ativa por interrupção de VBlank ou por `nanosleep`/temporização, reduzindo o uso de CPU.
- Adicionar `waitrequest` ou contador de ocupação da FIFO, evitando o polling.
- Compactar o envio de dados (por exemplo, carga de padrões em bloco).
- Expandir a leitura do hardware (framebuffer, atributos) para depuração.

## 11. Funcionalidades não atendidas e limitações

- O desempenho não foi medido com carga de CPU concorrente.
- Não há leitura de pixels ou de atributos de sprites a partir do hardware (limitação do protocolo atual).
- Polígonos (`cop_draw_rect`, `cop_draw_tri`) fazem parte da API, mas a cena atual do jogo é composta por tiles e sprites.

## 12. Estrutura do repositório

```
.
├── CoProcessador.qpf / .qsf        # projeto Quartus
├── DE1_SOC_golden_top.v
├── rtl/                            # RTL do coprocessador (núcleo, motores, rasterizadores, VGA, HPS)
├── memory_files/                   # RAMs e arquivos de inicialização (.mif)
├── ip/                             # PLLs
├── tb/                             # testbenches Verilog
├── output_files/                   # relatórios e CoProcessador.sof
├── hps_isw_handoff/                # arquivos de handoff do HPS
├── aux_files/                      # montador, simulador HTML, conversores, ISA
├── driver/
│   ├── makefile
│   ├── include/                    # cop_api.h, hps_0.h, input.h, acel.h, perf.h, ...
│   ├── src/                        # módulos em C
│   ├── src/asm/api.S               # driver em Assembly ARM
│   ├── assets/maze.txt
│   ├── tools/gen_pac_assets.py
│   └── pac_perf.csv                # medições de desempenho
└── docs/README_Problema2.md        # relatório do coprocessador
```

## 13. Equipe e referências

- **Integrantes:** Cauan dos Reis, Diego dos Santos Barros Santana e Heitor Abdalla Mascarenhas
- **Instituição:** Universidade Estadual de Feira de Santana — Departamento de Tecnologia, Área de Eletrônica
- **Disciplina:** MI – Sistemas Digitais · **Período:** 2026.2 · **Problema 3**

**Referências**

- Enunciado do Problema 3, MI – Sistemas Digitais, UEFS, 2026.2.
- Intel. *Avalon Interface Specifications* (Avalon-MM).
- Terasic / FPGA Academy. *DE1-SoC User Manual*: https://fpgacademy.org/boards.html
- Analog Devices. *ADXL345 Datasheet*.
- Laboratório de Eletrônica Digital e Sistemas (LEDS): https://sites.google.com/uefs.br/ltec3-leds
