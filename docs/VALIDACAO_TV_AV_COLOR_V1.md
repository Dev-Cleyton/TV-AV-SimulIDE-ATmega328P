# TV_AV_COLOR V1 — Relatório de Validação

Data: 28/11/2026

## Ambiente
- SimulIDE 1.1.0-SR2 personalizado
- Qt 5.12.12 / MinGW 64 bits
- Compilação Release, -j1
- ATmega328P, 16 MHz
- Resolução: 128 x 96 pixels

## Componentes
- TV_AV V7.1
- TV_AV V8
- TV_AV_COLOR V1

## Resultados
- Compilação do novo componente concluída sem erros
- Três televisões funcionando simultaneamente
- Menu exibido corretamente
- Jogo CORRIDA executado
- Tela de fim de jogo exibida
- Modo ANIMAR exibido
- Renderização colorida funcionando

## Circuito
circuitos/TV_V9_COLOR_TESTE.sim1

## Firmware
firmware/V8_4_CORRIDA/NTSC_PAL_TV.hex

## Limitação
A TV_AV_COLOR V1 aplica pseudocores ao sinal
monocromático existente.

As cores não são transmitidas individualmente
pelo firmware. A implementação de RGB por pixel
depende de uma evolução do protocolo de vídeo.

## Próxima etapa
Estudar transmissão de cores controladas pelo
ATmega328P e validar o novo protocolo.
