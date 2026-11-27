# Relatório técnico resumido — TV_AV

## Objetivo

Criar uma televisão virtual monocromática integrada ao SimulIDE que represente imagens transmitidas por um ATmega328P, usando sinais digitais de sincronismo e vídeo.

## Ferramentas e arquitetura

A implementação utilizou o código-fonte do SimulIDE 1.1.0-SR2 com Qt/C++ e firmware C para ATmega328P a 16 MHz. O protocolo possui SYNC em PB0 e VIDEO em PB1, com referência GND. Os controles do menu usam PC0 e PC1 com pull-ups internos.

## Desenvolvimento

A evolução iniciou com desenho gráfico estático (V1), pinos (V2), leitura elétrica (V3), testes de framebuffer (V4) e correções de estabilidade. A V5 mostrou imagens efetivamente transmitidas pelo microcontrolador. A V6 passou a exibir texto, figuras e animações. A V7 adotou resolução 128 × 96; a V7.1 incorporou buffer duplo para reduzir o efeito de piscar. A V8 foi criada como segundo componente, preservando a V7.1, e recebeu menu controlado por botões. As V8.1/V8.2 acrescentaram aplicações e testes gráficos.

## Resultados observados

Foram demonstradas duas TVs independentes na biblioteca do SimulIDE, imagens monocromáticas recebidas do ATmega328P, textos, desenhos, animações e menu interativo. A estabilidade e a taxa de atualização devem ser reportadas com base nas verificações da versão final. A V8.2 apresentou defeitos visuais em textos e xadrez; uma correção V8.2.1 foi preparada e deve ser validada antes de ser descrita como concluída.

## Limitações

O sistema atual **não implementa PAL/NTSC composto**, pois usa SYNC e VIDEO separados. O ATmega328P possui 2 KB de SRAM; um framebuffer monocromático 128 × 96 consome 1.536 bytes. O simulador pode operar abaixo da velocidade real.

## Conclusão

O objetivo funcional de produzir vídeo digital experimental com ATmega328P para um componente virtual personalizado foi alcançado nos testes relatados. A publicação deve preservar códigos e evidências da versão estável, além de explicitar as limitações pendentes.

## Trabalhos futuros

Otimização da memória, jogos completos, bitmaps mais elaborados, medições temporais automatizadas, escala de cinza e eventual pesquisa de vídeo composto analógico.
