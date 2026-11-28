# TV_AV V8.4 — CORRIDA

Data da validação: 28/11/2026

## Ambiente
- SimulIDE 1.1.0-SR2 personalizado
- Qt 5.12.12 / MinGW 64 bits
- ATmega328P, 16 MHz
- Displays TV_AV e TV_AV_V8
- Resolução: 128 x 96 pixels

## Testes realizados
- Inicialização das duas televisões
- Exibição simultânea do menu
- Navegação pelos botões
- DESENHO
- ANIMAR
- IMAGENS
- CORRIDA
- Compilação Release do SimulIDE

## Resultado
Os testes funcionais foram aprovados no
simulador em 28/11/2026.

O título experimental "V84 X0" foi mantido.

## Observações
O sinal de vídeo utilizado é digital e
personalizado para o SimulIDE, não sendo
uma implementação física completa de NTSC/PAL.

A correspondência entre o código-fonte e
o HEX deve ser confirmada por recompilação.

## Próxima evolução
Criação de uma terceira televisão:
TV_AV_COLOR.
