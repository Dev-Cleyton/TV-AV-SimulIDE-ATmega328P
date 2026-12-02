# Homologação visual — SimulIDE UX V5.0 RC1

**Data:** 1º de dezembro de 2026, horário de Brasília (capturas enviadas pelo usuário).  
**Ambiente informado:** Windows 10, SimulIDE 1.1.0-SR2 personalizado, Qt 5.12.12 / MinGW64, compilação Release.  
**Classificação:** *release candidate*, não versão estável.

## Evidências verificáveis

1. `EVIDENCIAS/01_layout_automatico.webp` — modo *Usar packages* e *Organizar conexões (beta)* marcados. Fios ortogonais e distribuição por caminhos visíveis, zoom 69%; dados na tela: 11 componentes, 3 junções, 16 fios, 1 package, 10 símbolos automáticos, 0 blocos genéricos.
2. `EVIDENCIAS/02_mapa_v3_comparacao.webp` — *Usar packages* desmarcado, mapa topológico V3 preservado, 11 componentes, 3 junções e 16 trechos.
3. `EVIDENCIAS/03_layout_sem_organizar.webp` — *Usar packages* marcado e *Organizar conexões* desmarcado, visualização da disposição anterior em zoom 50%.

**Aprovado visualmente:** execução do novo código Windows, abertura da janela V5, renderização do layout ortogonal, alternância dos modos, zoom e contadores consistentes.

**Pendente de prova:** realce em laranja ao selecionar uma linha da tabela; regresso ao layout após edição + Atualizar; ensaio com as quatro TVs; rodar um teste com componentes adicionais; avaliação de desempenho; teste de distribuição em outro Windows.

## Limitações observadas

- Parte dos fios ainda cruza outros fios; alguns segmentos se aproximam ou atravessam áreas de componentes. O desenho é heurístico e exige melhoria de afastamentos e roteamento.
- O modo não é uma montagem física fiel, e `.package` não equivale necessariamente a encapsulamento ou pinagem real validada em datasheet.
- A correspondência 1 package + 10 símbolos foi verificada neste circuito, não é taxa de cobertura do catálogo inteiro.
- A imagem *Stopped* do SimulIDE e as capturas da Vista Física não comprovam funcionamento elétrico dos LEDs nem das quatro TVs nesta RC.

**Decisão:** apta para versionamento como RC1 de código-fonte em branch separada, mediante conferência da licença do snapshot de origem; ainda não apta a declarar *Release estável* ou distribuir executável a terceiros.
