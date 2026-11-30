# Doom na DE1-SoC: primeira etapa do port

Esta pasta adapta o raycaster original para o coprocessador grafico do projeto
MI-Projeto-SD. O backend padrao e `COPROC/COPROC.h`; a aplicacao nao acessa
registradores MMIO nem framebuffer diretamente.

## Compilacao

Na DE1-SoC, com o driver e a RTL passiva programados:

```sh
cd driver
make doom
sudo ./doom_game
```

O `sudo` pode ser necessario para `/dev/mem` e `/dev/input/event*`. Ajuste as
permissoes/grupos do Linux embarcado conforme a configuracao da placa.

No computador de desenvolvimento, os testes que nao precisam da placa sao:

```sh
make doom-check
make doom-test
```

- `doom-check` verifica a sintaxe C da aplicacao e da camada de entrada.
- `doom-test` testa os eventos W/S e o delta relativo do mouse, alem do
  mapeamento de cores e retangulos para os comandos da API.

Esses testes nao substituem a compilacao ARM nem a execucao fisica na DE1-SoC.

## Backend e desenho

- A resolucao usada e 320 x 240, conforme `cop_api.h`.
- A paleta 0 recebe as cores do Doom e suas variantes sombreadas.
- Cada coluna do raycaster e enviada como um unico `cop_draw_rect` de largura
  1. As linhas da mira tambem usam retangulos preenchidos.
- `EndDrawing` usa `cop_present`, que envia HALT e aguarda a troca de buffer.
- W/S movimentam para frente/tras, A/D fazem deslocamento lateral, o mouse
  gira a camera, botao esquerdo dispara e ESC encerra.
- Nesta etapa, o placar e impresso no console serial; uma HUD VGA sera portada
  depois de validar o desenho basico.

Antes do Doom, recomenda-se executar o teste de regressao `estrelas` com o
mesmo bitstream para confirmar que HPS, ponte Lightweight e coprocessador
estao operacionais.

## Limites desta etapa

O port ainda nao implementa menu, pausa/reinicio, leitura do acelerometro,
medicao formal de latencia/FPS ou os requisitos de mecanica do PBL03. A primeira
validacao fisica deve confirmar inicializacao, paleta, desenho de colunas e
sincronizacao de quadro antes dessas extensoes.
