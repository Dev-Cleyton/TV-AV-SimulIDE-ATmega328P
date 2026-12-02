# SimulIDE UX Pro V5.2 — consolidação de modificações

<!-- INICIO_CREDITOS_CONSOLIDADOS_UX_2026 -->
**Créditos da edição modificada (2026):** Cleyton Junior dos Santos (Cleyton Jr dos Santos) — desenvolvimento, integração e validação da linha UX. Software original: Santiago González e colaboradores. Projeto **não oficial**, sem endosso dos mantenedores. Ver [atribuições](docs/CREDITOS_E_LICENCIAMENTO.md) e [histórico de todas as etapas](docs/HISTORICO_UX.md).
<!-- FIM_CREDITOS_CONSOLIDADOS_UX_2026 -->


> Projeto comunitário experimental e **não oficial**, desenvolvido sobre SimulIDE 1.1.0-SR2. Esta entrega encerra a fase atual de desenvolvimento da interface. **Não é um SimulIDE completo, não inclui executável nem representa montagem física certificada.**

## Finalidade

Reaproveitar o editor nativo do SimulIDE e reduzir o trabalho de manutenção: a edição de componentes, fios e pontos de conexão acontece no esquemático principal. O painel **Conferência de Ligações** oferece uma visualização auxiliar da topologia e uma tabela de fios.

## Funcionalidades presentes

- Conexão Inteligente V2: indicação de pontos de conexão e fios.
- Botão Grade: mostrar/ocultar a grade na barra principal.
- Painel auxiliar de conferência: componentes, junções, fios e tabela de conexões.
- Leitura experimental de arquivos `.package`, com verificação dos IDs dos terminais.
- Símbolos esquemáticos gerados por família, zoom e mostrar/ocultar tabela.
- Acesso ao editor nativo com **Editar no circuito**.
- **Localizar fio selecionado**, cuja validação completa depende de selecionar uma linha da tabela e conferir o resultado no editor.
- Layout automático legado disponível como **beta**, não recomendado para esquemáticos complexos.

## Limitações conhecidas

1. O roteamento automático pode introduzir cruzamentos e linhas muito longas.
2. A vista auxiliar **não substitui o editor esquemático original** nem produz um esquema físico validado.
3. `.package` contém principalmente geometria/terminais gráficos; não é prova de pinagem física.
4. Não foi concluída uma avaliação completa de todos os componentes e dispositivos do SimulIDE.
5. A homologação registrada inclui a compilação do aplicativo no Windows e capturas de interface; não afirma teste exaustivo do botão Localizar fio nem de todos os circuitos de TV.

## Conteúdo

- `fontes/src/gui/circuitwidget/`: quatro arquivos C++/Qt alterados, consolidados a partir das versões UX V3–V5.2.
- `evidencias/`: imagens da V5.2 fornecidas durante a homologação.
- `licencas_origem/`: arquivos `COPYING` e `copyright.txt` da árvore SimulIDE original (copiados durante a preparação).
- `docs/`: instalação/reprodução, licenciamento, validação e notas de versão.
- `MANIFESTO_SHA256.json`: hashes dos arquivos de código-fonte publicados.

## Compilação

Aplique os quatro arquivos da pasta `fontes/` à **mesma árvore base SimulIDE 1.1.0-SR2** utilizada no desenvolvimento, mantendo os demais arquivos do projeto original. Compile com **Qt 5.12.12, MinGW64, Release**. A distribuição de um binário exige fornecer seu código-fonte correspondente e dependências de compilação/distribuição de acordo com as licenças aplicáveis.

Não copie os arquivos em versões diferentes do SimulIDE sem testar compatibilidade. **Faça backup** antes de substituir fontes.

## Histórico preservado

A versão de televisão **TV_AV v1.4.0** e a branch UX V5.0 RC1 continuam preservadas; a V5.2 apenas consolida as melhorias da interface. A V5.1 hierárquica permanece como etapa experimental intermediária, não publicada como versão aprovada.

## Origem e licença

Modificações sobre código de Santiago González e colaboradores. Consulte `licencas_origem/COPYING`, `licencas_origem/copyright.txt` e `docs/LICENCIAMENTO.md`. **Não é um lançamento oficial dos mantenedores do SimulIDE.**
