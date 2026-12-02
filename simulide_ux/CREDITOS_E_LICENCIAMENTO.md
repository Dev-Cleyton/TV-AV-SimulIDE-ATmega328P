# Créditos, origem e licenciamento — SimulIDE UX

**Consolidação de 2 de dezembro de 2026.** Este aviso se aplica à linha de modificações **SimulIDE UX V1/V2, V3, V4.x, V5.0 RC1, V5.1 RC1 e UX Pro V5.2** descrita neste repositório. Ele **não altera retroativamente** a licença de nenhum arquivo ou lançamento anterior.

## Origem e autoria

- **SimulIDE original:** Santiago González e demais colaboradores do projeto original, conforme os avisos existentes nos arquivos-fonte e em `copyright.txt`.
- **Modificações da linha UX:** **Cleyton Junior dos Santos** (também identificado como **Cleyton Jr dos Santos**) — desenvolvimento, integração e validação das melhorias de interface do projeto independente, em 2026.
- **Natureza da distribuição:** variante comunitária **não oficial**, sem declaração de aprovação, afiliação ou endosso dos mantenedores originais.

Este crédito não atribui a Cleyton a autoria do simulador original, dos componentes originais ou das contribuições de terceiros.

## Licenças da árvore efetivamente modificada

A árvore **SimulIDE 1.1.0-SR2** utilizada para compilar esta variante contém:

1. **`COPYING`** — texto integral da **GNU Affero General Public License, versão 3 (AGPLv3)**.
2. **`copyright.txt`** — estabelece que os arquivos de Santiago González estão sob **AGPLv3**, e o código contribuído por outros autores está sob **GPLv3**, observados os avisos particulares e as opções de versões posteriores indicadas nesses documentos.
3. **Cabeçalhos de fontes** — devem ser preservados, incluindo o crédito original em `circuitwidget.cpp` e outras unidades modificadas.

A presença de `LICENSE_GPL-3.0.txt` no snapshot histórico **UX V3** **não** transforma todos os arquivos derivados do SimulIDE em GPLv3. Essa descrição antiga foi imprecisa; este documento e a retificação na documentação V3 esclarecem a situação.

As modificações derivadas dos arquivos originais são compartilhadas **sob os termos compatíveis com as respectivas licenças originais**. Este documento não cria uma nova licença proprietária nem substitui `COPYING`, `copyright.txt` e os avisos existentes.

**Para distribuir um executável**, é preciso disponibilizar o código-fonte correspondente completo, informações necessárias de construção e os demais avisos exigidos pelas licenças aplicáveis. Os ZIPs de “fontes modificadas” deste repositório **não** são, por si só, um pacote completo do código-fonte de todo o SimulIDE compilado.

## Identificação das modificações

As principais mudanças realizadas em 2026 estão documentadas em [HISTORICO_UX.md](HISTORICO_UX.md): Conexão Inteligente, Grade opcional, painel de conferência de ligações, associação experimental de `.package`, símbolos, zoom e integração com edição nativa. O auto-roteamento permanece experimental e **não** foi declarado pronto para montagem elétrica física nem como validador da pinagem de dispositivos reais.

## Avisos e limites

- Software fornecido **sem garantia**, nos limites legais e nos termos das licenças aplicáveis.
- Distribuição **não oficial**. O nome SimulIDE identifica a origem do programa; não indica patrocínio ou chancela dos mantenedores.
- Não foram incorporadas bibliotecas externas de footprints de terceiros ao pacote UX.
- Para mudanças de licença ou distribuição de binários, consulte os textos originais e, se necessário, orientação jurídica específica.

## Documentação de referência

- [GNU AGPLv3 — texto oficial](https://www.gnu.org/licenses/agpl-3.0.html)
- [GNU GPLv3 — texto oficial](https://www.gnu.org/licenses/gpl-3.0.html)
- Origem técnica: `SimulIDE 1.1.0-SR2` e sua árvore `COPYING` / `copyright.txt`.
- Em `UX_PRO_V5_2_FINAL/licencas_origem/`, constam as cópias do código-base utilizadas na consolidação; em `experimental/V5_0_RC1/licencas_origem/`, as cópias registradas na V5 RC1.
