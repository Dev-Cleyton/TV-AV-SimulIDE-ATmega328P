# SimulIDE UX V3 — Interface de conexões, Grade e Vista Física (topológica)

<!-- INICIO_CREDITOS_CONSOLIDADOS_UX_2026 -->
> **Consolidação da linha UX (02/12/2026).** Consulte [créditos e licenças](CREDITOS_E_LICENCIAMENTO.md) e [histórico completo V1–V5.2](HISTORICO_UX.md). Este README nasceu na V3 e permanece como registro histórico; a versão consolidada mais recente está em [`UX_PRO_V5_2_FINAL`](UX_PRO_V5_2_FINAL/). Os fontes originais possuem avisos AGPLv3/GPLv3 aplicáveis, conforme `COPYING` e `copyright.txt`. Projeto modificado **não oficial**.
<!-- FIM_CREDITOS_CONSOLIDADOS_UX_2026 -->


**Linha de desenvolvimento experimental**, separada da entrega das TVs `v1.4.0`.

Esta pasta reúne as modificações feitas no **SimulIDE 1.1.0-SR2**, testadas no Windows com **Qt 5.12.12 / MinGW 64 bits**. O projeto preserva o comportamento elétrico do simulador e não modifica o firmware do ATmega328P nem os componentes personalizados das TVs.

## Recursos

| Recurso | Escopo da V3 |
|---|---|
| Conexão Inteligente V2 | Destaque laranja de alvo válido; confirmação verde ao iniciar/concluir conexões; pontos de junção e fios existentes |
| Grade na barra principal | Botão ao lado da engrenagem; opção mostrar/ocultar; atalho `Ctrl+G`; usa a preferência existente `Circuit/hideGrid` |
| Vista Física — Etapa 1 | Janela com **mapa topológico ilustrativo**, tabela de trechos conectados, identificação de terminais e nós; ações Atualizar ligações e Copiar tabela |

> **Limite:** a Vista Física V3 **não** apresenta encapsulamentos reais, posições físicas, pinagem de DIP/SMD, PCB, breadboard ou roteamento físico. O nome "Vista Física" identifica o recurso planejado, mas a implementação atual é um **mapa topológico** baseado nos identificadores de pinos que o SimulIDE fornece.

## Fontes e localização

Arquivos substituídos na árvore de código-fonte do SimulIDE:

```text
fontes/src/gui/circuitwidget/
├── circuit.cpp             # UX conexão inteligente + grade
├── circuit.h               # definições de suporte da V2
├── circuitwidget.cpp       # botões + janela topológica
└── circuitwidget.h         # declarações da interface
```

Os arquivos precisam ser usados **em conjunto**, sobre a base compatível **SimulIDE 1.1.0-SR2**. Não são uma instalação autônoma do simulador.

## Documentação

- [Instalação/compilação e restauração](docs/INSTALACAO_E_REPRODUCAO.md)
- [Validação e evidências visuais](docs/VALIDACAO_FUNCIONAL_V3.md)
- [Direitos autorais, origem e distribuição](docs/LICENCIAMENTO_E_ORIGEM.md)
- [Manifesto dos arquivos copiados](MANIFESTO_FONTES.json)

## Evidências

![Grade ativada no SimulIDE UX V3](evidencias/01_grade_ativada.png)

![Grade desativada no SimulIDE UX V3](evidencias/02_grade_desativada.png)

![Vista Física V3 com mapa e tabela topológicos](evidencias/03_vista_fisica_topologica.png)

## Histórico resumido

- **V1:** confirmação visual básica após ligação em terminal.
- **V2:** marcação desde o primeiro terminal e suporte visual a junções sobre fios existentes; validada com teste de LEDs.
- **V3 (01/12/2026):** Grade na barra principal + Vista Física topológica inicial. Validação visual relatada pelo autor.

## Observações

- O repositório das TVs permanece com a tag **`v1.4.0`** imutável.
- Esta branch não cria uma nova versão estável do aplicativo SimulIDE original.
- Nenhuma biblioteca externa de encapsulamentos foi incorporada.
- **Licenciamento (retificado em 02/12/2026):** arquivos derivados do SimulIDE observam AGPLv3/GPLv3 conforme autoria e avisos originais em `COPYING` e `copyright.txt`; preservar os créditos de todos os autores. Consulte a documentação de licenciamento antes de redistribuir.
