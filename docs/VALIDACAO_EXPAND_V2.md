# TV_AV Expand V2 — Validação funcional

Data: 28/11/2026

## Ambiente

- SimulIDE 1.1.0-SR2 personalizado
- Qt 5.12.12 / MinGW 64 bits
- Compilação Release
- ATmega328P, 16 MHz

## Componentes atualizados

- TV_AV V7.1
- TV_AV V8
- TV_AV_COLOR V1

## Resultados verificados

- Compilação concluída sem erros
- Botão Expand discreto nas três TVs
- Abertura da janela ampliada
- Janela ampliada permanece em primeiro plano
- Exibição do menu
- Execução do jogo CORRIDA
- Exibição do modo ANIMAR
- Preservação das pseudocores na TV_AV_COLOR

## Observação de estabilidade

Uma versão anterior do Expand apresentou
encerramento inesperado do SimulIDE.

A correção V2 foi compilada e passou nos
testes funcionais apresentados.

O teste prolongado de estabilidade permanece
pendente. A ausência definitiva de travamentos
ainda não foi comprovada.

## Compatibilidade

O firmware V8.4 foi mantido.
Os sinais SYNC, VIDEO e GND permanecem iguais.
A resolução lógica continua em 128 x 96 pixels.
