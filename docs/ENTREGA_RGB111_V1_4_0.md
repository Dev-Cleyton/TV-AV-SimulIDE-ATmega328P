# TV_AV RGB111 - Entrega v1.4.0

Data: 01/12/2026

## Objetivo
Demonstrar geracao de video pelo ATmega328P
com quatro televisoes personalizadas no SimulIDE.

## Hardware simulado
- ATmega328P: 16 MHz
- PB0: sincronismo (SYNC)
- PB1: video e informacoes RGB111
- GND: referencia comum
- PC0 e PC1: botoes

## Componentes
- TV_AV: monocromatica
- TV_AV_V8: monocromatica
- TV_AV_COLOR: pseudocores
- TV_AV_RGB: cores controladas pelo firmware

Resolucao logica: 128 x 96 pixels.

## Circuitos de entrega
- circuitos/TV_RGB111_4_TVS_TESTE.sim1
- circuitos/TV_RGB111_PALETA_8_CORES_TESTE.sim1

## Firmwares
- firmware/RGB111_EXPERIMENTAL/build/RGB111.hex
- firmware/RGB111_PALETA_TESTE/build/RGB111_PALETA.hex

## Validacao
- Compilacao Qt Creator Release: aprovada
- Compilacao AVR-GCC 7.3.0: aprovada
- Quatro TVs simultaneas: teste funcional aprovado
- Menu, animacao, corrida e imagens: testados
- Expansao de imagem: testada
- Paleta RGB111: validacao visual realizada
- Codigo preto 000: sem verificacao eletrica independente

## Memoria do firmware principal
- Flash: 5314 bytes (16,2%)
- SRAM estatica: 1802 bytes (88,0%)
- SRAM restante: 246 bytes

## Limites
A estabilidade prolongada nao possui registro
quantitativo nesta documentacao.

O uso elevado de SRAM exige atencao a pilha.
A paleta RGB111 trabalha com oito combinacoes,
sem equivaler a RGB888 por pixel.

## Reproducibilidade
O projeto depende da versao personalizada do
SimulIDE 1.1.0-SR2 e do componente TV_AV_RGB.
O repositorio contem os fontes de integracao,
mas nao substitui a compilacao do SimulIDE
personalizado.
