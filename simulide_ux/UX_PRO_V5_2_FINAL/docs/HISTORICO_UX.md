# Histórico da linha SimulIDE UX — 2026

**Histórico consolidado em 2 de dezembro de 2026.** Este registro descreve os marcos de desenvolvimento, **sem substituir** os commits, as evidências e os textos de licenciamento das versões originais.

| Etapa | Evolução e situação documentada |
|---|---|
| **UX V1** | Primeiros indicadores visuais de ligação e terminal. Protótipo inicial. |
| **UX Conexão Inteligente V2** | Indicadores laranja e verde, junções e conexão em fios existentes; testada com circuito de LEDs. |
| **UX V3** | Grade opcional junto à engrenagem e Vista Física V1 como mapa **topológico** com tabela de ligações. Branch `feat/simulide-ux-v3`, commit `01024a1`. |
| **UX V4.0–V4.2** | Inventário do catálogo e interpretação experimental de arquivos `.package`, SVG gerados automaticamente; ferramentas de pesquisa/protótipo, sem validação de encapsulamento físico. |
| **UX V4.3 / V4.3.1** | Integração experimental de packages; correção de agrupamento de terminais `Tunnel` de CIs. Primeiro `74HC00.package` associado em teste. |
| **UX V4.3.2** | Símbolos por família, LEDs, resistores, fontes, terra e junções; permaneceu esquemática, sem pinagem física certificada. |
| **UX V4.4** | Zoom, enquadramento e controle de exibição da tabela testados. |
| **UX V5.0 RC1** | Layout automático e fios ortogonais experimentais; reconhecidas limitações de roteamento e cruzamento. Branch `feat/simulide-ux-v5-layout`, commit `0971335`. |
| **UX V5.1 RC1** | Experimento local de organização hierárquica e desvio de obstáculos. Testado no Windows após ajuste da API Qt 5.12.12; resultado gráfico não homologado como versão final. |
| **UX Pro V5.2** | Consolidação: painel de conferência de ligações, edição mantida no **editor nativo** do SimulIDE, recursos de navegação e layout legado opcional. **Fontes modificadas; sem executável ou instalador oficial.** |

## Relação com o projeto das televisões

A entrega **TV_AV v1.4.0** (tag `v1.4.0`, commit `20c2352`) é uma linha distinta e foi preservada. Este histórico não modifica tags nem arquivos de firmware, `.sim1` ou funcionamento das TVs.

## Decisão de encerramento

O roteador automático experimental **não será tratado como ferramenta profissional plenamente homologada**. A solução consolidada usa o editor nativo para mover componentes e fios; o painel UX é auxiliar para inspecionar as ligações.

## Créditos e licenças

Consulte [CREDITOS_E_LICENCIAMENTO.md](CREDITOS_E_LICENCIAMENTO.md). A documentação histórica UX V3 continha descrição excessivamente genérica de “GPLv3”; a consolidação registra que a árvore usada neste projeto inclui **AGPLv3** para os arquivos de Santiago González e **GPLv3** para contribuições de outros autores, conforme `copyright.txt`.
