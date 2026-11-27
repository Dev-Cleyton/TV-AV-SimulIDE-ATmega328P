# Histórico de versões — TV_AV / SimulIDE / ATmega328P

## Escopo

Este documento registra a evolução experimental da televisão virtual **TV_AV**, desenvolvida como componente personalizado do **SimulIDE 1.1.0-SR2** e acionada pelo **ATmega328P a 16 MHz**. O projeto utiliza os sinais digitais separados `SYNC` (PB0) e `VIDEO` (PB1), além de referência `GND`; **não é um decodificador de vídeo composto PAL/NTSC**.

Os pacotes ZIP originais estão em [`historico_versoes/`](../historico_versoes/). São mantidos para rastreabilidade e pesquisa, inclusive quando contêm implementações incompletas ou com falhas. **Para reproduzir o resultado funcional, utilize os arquivos da pasta `componentes/`, o circuito `circuitos/TV.sim1` e os firmwares identificados como validados, e consulte `docs/INSTALACAO.md`.**

## Linha de evolução

| Versão | Pacote preservado | Principal alteração | Estado observado |
|---|---|---|---|
| V1 | `TV_AV_v1.zip` | Primeira tela gráfica e padrão de teste | Renderização confirmada |
| V2 | `TV_AV_V2_pinos.zip` | Criação das entradas `SYNC`, `VIDEO` e `GND` | Terminais visíveis; conexão corrigida depois |
| V3 | `TV_AV_V3_leitura_eletrica.zip` | Leitura de níveis elétricos e indicadores | Leitura inicial; pinos não conectavam corretamente |
| V4 | `TV_AV_V4_prototipo.zip` | Primeira reconstrução monocromática de linhas e pixels | Travamentos durante simulação |
| V4.1 | `TV_AV_V4_1_estabilidade.zip` | Tentativa de limitar atualizações gráficas | Travamento persistiu |
| V5 | `TV_AV_V5_teste_integrado.zip` | Padrões gerados pelo ATmega328P na televisão | Imagem funcional confirmada |
| V6 | `TV_AV_V6_texto_desenhos_animacao.zip` | Fonte bitmap, texto, formas e animação | Funcionamento confirmado |
| V7 | `TV_AV_V7_resolucao_textos_animacao.zip` | Ampliação de 64 × 48 para 128 × 96 pixels | Funcionamento confirmado; havia piscar |
| V7.1 | `TV_AV_V7_1_anti_piscar.zip` | Buffer duplo para reduzir piscar | Melhoria confirmada; preservada como `TV_AV` |
| V8 | `TV_AV_V8_duas_tvs_menu.zip` | Segundo componente independente, `TV_AV_V8`, com menu e botões | Duas TVs e navegação confirmadas |
| V8.1 | `TV_AV_V8_1_menu_desenho_animacao_xadrez.zip` | Aplicações interativas e controles | Firmware compilado e executado; desenho e animação confirmados, xadrez apresentou problemas visuais |
| V8.2 | `TV_AV_V8_2_firmware_completo.zip` | Biblioteca gráfica, bitmaps e ajustes no xadrez | Experimental; textos espelhados e xadrez pouco legível nas capturas |

**Observação:** a correção V8.2.1 foi preparada em etapa posterior, mas não aparece entre os 12 pacotes copiados da pasta de histórico e não deve ser descrita como validada sem um novo teste.

## Marcos técnicos

1. Compilação do SimulIDE com **Qt 5.12.12**, **Qt Creator 5.0.2** e **MinGW 7.3.0 x64** no Windows 10.
2. Registro de novos componentes em `itemlibrary.cpp`; encapsulamento de `tvav.*` e `tvav8.*`.
3. Comunicação do ATmega328P pela saída digital `PB0/SYNC`, `PB1/VIDEO`, `GND` comum.
4. Renderização monocromática de **128 × 96 pixels**, com atualização por quadro e buffer duplo.
5. Menu controlado pelos botões `PC0` (**PRÓXIMO**) e `PC1` (**SELECIONAR/VOLTAR**).
6. Publicação dos códigos, circuito `.sim1`, evidências e firmwares HEX no GitHub.

## Limitações e orientações

- Os ZIPs antigos são **artefatos históricos**, não versões recomendadas para instalação. Não sobrescreva a V7.1/V8 estável com códigos da V3, V4 ou V4.1.
- O framebuffer monocromático de 128 × 96 ocupa aproximadamente **1.536 bytes de SRAM** no AVR, cuja SRAM total é de 2 KB.
- A exibição de alguns textos apresentou espelhamento horizontal, e o xadrez continuou em revisão nas capturas posteriores.
- O arquivo `TV.sim1` pode conter caminhos absolutos para um firmware `.hex`; em outro computador, selecione manualmente o HEX da pasta `firmware/compilado/`.
- O nome `NTSC_PAL_TV.hex` é apenas o nome do projeto original de firmware; **não implica suporte a PAL/NTSC analógico**.
- Ao redistribuir alterações no SimulIDE, preserve os avisos de autoria e verifique a licença aplicável do projeto original.

## Estado da publicação

A entrega funcional reúne as classes C++ das duas televisões, firmware AVR em C, firmware HEX compilado, circuito `.sim1`, README, documentação e evidências. Este histórico adiciona rastreabilidade, mas não substitui testes de reprodução em ambiente limpo.
