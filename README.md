# TV_AV — Televisão virtual programável com ATmega328P no SimulIDE

Protótipo didático de televisão monocromática desenvolvido como componente personalizado do **SimulIDE 1.1.0-SR2**. Um **ATmega328P a 16 MHz** envia sinais digitais separados de sincronismo e vídeo à TV, que reconstrói e exibe uma imagem de **128 × 96 pixels**.

> **Escopo:** este projeto implementa um protocolo experimental de vídeo digital de dois fios. **Não é um decodificador de vídeo composto PAL/NTSC** e não deve ser anunciado como tal.

## Funcionalidades demonstradas

- Registro e desenho de televisões personalizadas em **Saídas → Displays**.
- Dois componentes independentes: **TV_AV (V7.1)** e **TV_AV_V8 (V8)**.
- Entradas conectáveis `SYNC`, `VIDEO` e `GND`.
- Exibição monocromática de textos, retângulos, linhas, animações e padrões de teste.
- Menu interativo com botões conectados ao microcontrolador.
- Atualização gráfica com buffer duplo para reduzir o piscar.

## Ligações

| ATmega328P | TV / função |
|---|---|
| PB0 | SYNC |
| PB1 | VIDEO |
| GND | GND |
| PC0 | Botão PRÓXIMO ligado ao GND (pull-up interno) |
| PC1 | Botão SELECIONAR/VOLTAR ligado ao GND (pull-up interno) |

## Ambiente utilizado

- Windows 10 x64.
- SimulIDE 1.1.0-SR2, compilado a partir de seu código-fonte.
- Qt 5.12.12, Qt Creator 5.0.2, MinGW 7.3.0 x64.
- AVR-GCC / Microchip Studio para firmware do ATmega328P, 16 MHz, otimização `-Os`.

## Organização sugerida do repositório

```text
TV_AV/
├── componentes/
│   ├── tvav.cpp
│   ├── tvav.h
│   ├── tvav8.cpp
│   └── tvav8.h
├── firmware/
│   └── <firmware validado>.c
├── circuitos/
│   └── <projeto>.sim1
├── evidencias/
│   └── <capturas da simulacao>.png
├── docs/
│   ├── INSTALACAO.md
│   ├── VALIDACAO.md
│   └── RELATORIO_TECNICO.md
└── README.md
```

**Arquivos entre `< >` devem ser substituídos pelos seus arquivos reais antes da publicação.** Não publique arquivos ausentes como se estivessem incluídos.

## Instalação e execução

Consulte [docs/INSTALACAO.md](docs/INSTALACAO.md). A TV precisa de uma compilação personalizada do SimulIDE; apenas copiar o firmware para uma instalação comum do simulador **não cria** o componente.

## Situação dos testes

- **Confirmado por testes e capturas:** duas TVs na biblioteca; transmissão PB0/PB1; textos e desenhos; menu com botões; redução do piscar na V7.1; firmware V8.1 em execução.
- **Em revisão:** xadrez e ajustes de orientação gráfica na V8.2.1. Não descreva essa correção como homologada até executar novos testes.
- **Não implementado:** PAL/NTSC composto, áudio e escala de cinza.

## Créditos e licenciamento

Este desenvolvimento modifica o SimulIDE. Preserve os avisos de copyright e as condições da licença da **versão original**; consulte os arquivos `copyright.txt`/licença da cópia-fonte que você utilizou antes de publicar redistribuições ou executáveis. Identifique claramente quais arquivos foram alterados neste projeto.

---

## TV_AV V8.4 — CORRIDA

Atualização validada no SimulIDE em 28/11/2026.

### Funcionalidades

- Duas televisões personalizadas de 128 x 96 pixels
- Simulação com ATmega328P de 16 MHz
- Menu interativo
- Modos DESENHO, ANIMAR e IMAGENS
- Jogo CORRIDA com comandos interativos
- Compilação Release do SimulIDE personalizado

### Arquivos da versão

- Firmware: `firmware/V8_4_CORRIDA/`
- Circuito: `circuitos/TV_V8_4_CORRIDA.sim1`
- Validação: `docs/VALIDACAO_V8_4.md`

O sistema utiliza vídeo digital personalizado para o
SimulIDE, não sendo uma implementação analógica completa
de NTSC/PAL.

O código-fonte acompanha o HEX utilizado na versão.
A equivalência binária entre ambos ainda requer
verificação por recompilação.

### Próxima evolução

Desenvolvimento do componente TV_AV_COLOR.

---

## TV_AV_COLOR V1 — Três televisões simultâneas

Evolução do projeto validada em 28/11/2026.

A nova TV_AV_COLOR funciona simultaneamente com
a TV_AV V7.1 e a TV_AV V8, utilizando os mesmos
sinais de sincronismo e vídeo.

### Funcionalidades verificadas

- Exibição simultânea nas três televisões
- Menu interativo
- Jogo CORRIDA
- Tela de fim de jogo
- Modo ANIMAR
- Renderização em pseudocores

### Arquivos

- `componentes/tvavcolor.cpp`
- `componentes/tvavcolor.h`
- `circuitos/TV_V9_COLOR_TESTE.sim1`
- `docs/VALIDACAO_TV_AV_COLOR_V1.md`

A versão V1 utiliza pseudocores definidas no
visualizador. Não transmite RGB independente
por pixel.

A V8.4 permanece preservada na tag v1.1.0.

---

## v1.3.0 — Expand V2

As três televisões personalizadas possuem
um botão discreto para ampliar a imagem.

A janela ampliada permanece visível durante
a interação com o SimulIDE.

Componentes:
- TV_AV V7.1
- TV_AV V8
- TV_AV_COLOR V1

A atualização preserva o firmware e os circuitos
da versão anterior.

Consulte `docs/VALIDACAO_EXPAND_V2.md`.

A validação prolongada de estabilidade
permanece pendente.

---

## v1.4.0 - RGB111

Quarta televisao personalizada com cores
controladas pelo ATmega328P, sem pinos extras.

Inclui circuito com quatro TVs, firmware HEX,
teste da paleta e documentacao tecnica.

Consulte `docs/ENTREGA_RGB111_V1_4_0.md`
e `docs/VALIDACAO_PALETA_RGB111.md`.

---

## Autoria, creditos e licenciamento

### Projeto original

SimulIDE - Santiago González e respectivos colaboradores.

Site oficial: https://simulide.com/

### Contribuicao academica independente

Cleyton Junior dos Santos
Engenharia da Computacao - UEMG, Divinopolis.
2026.

Contribuicoes registradas no historico Git:

- 27/11/2026: TV-AV e aplicacoes interativas.
- 28/11/2026: TV-AV Color V1.
- 28/11/2026: Expand V2.
- 30/11/2026: TV-AV RGB111 experimental.

Este repositorio nao representa uma distribuicao
oficial do SimulIDE.

A autoria e os direitos dos desenvolvedores
originais permanecem reconhecidos.

### Licenciamento

- [Informacoes de licenciamento](LICENSE.md)
- [Creditos e reconhecimentos](NOTICE.md)
- [Copyright original](copyright.txt)
- [GNU GPL v3](LICENSES/GPL-3.0.txt)
- [GNU AGPL v3](LICENSES/AGPL-3.0.txt)

As licencas originais devem ser respeitadas.
A titularidade e o licenciamento das contribuicoes
independentes devem ser avaliados conforme sua origem.
