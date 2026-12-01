# Relatório de validação — SimulIDE UX V3

**Data da observação:** 01/12/2026

## Ambiente informado

- SimulIDE **1.1.0-SR2** personalizado, executado no Windows 10.
- Qt **5.12.12**, MinGW 64 bits, compilação **Release**, com projeto `SimulIDE.pro` já existente.
- Simulação elétrica em circuito demonstrativo com fonte, chave, resistor de **100 Ω**, LED, GND e terminal de prova.

## Critérios e evidências

| Critério | Evidência disponível | Estado |
|---|---|---|
| Botão Grade imediatamente após a engrenagem | Capturas `01_grade_ativada.png` e `02_grade_desativada.png` | Demonstrado |
| Grade alterna ligada/desligada | Duas capturas do mesmo circuito | Demonstrado |
| Botão Vista Física aparece ao lado de Grade | Capturas da barra superior | Demonstrado |
| Janela Vista Física abre | Captura `03_vista_fisica_topologica.png` | Demonstrado |
| Mapa de componentes/terminais | Janela com blocos conectados | Demonstrado |
| Tabela de fios | Janela exibe cinco trechos | Demonstrado |
| Identificação de uma junção | Janela identifica um nó | Demonstrado |
| Circuito em simulação | Indicador Running e terminal de prova mostrando 2,42 V | Demonstrado no exemplo |
| Conexão Inteligente V2 preservada | Testes e capturas anteriores aprovados pelo usuário; código foi mantido | Confirmado pelo usuário; regressão ampla não documentada |
| Atalho `Ctrl+G` | Implementado no código | Teste manual específico não documentado |
| Botão Copiar tabela | Implementado no código | Teste manual específico não documentado |
| Atualização após editar o circuito | Implementado no código via botão Atualizar ligações | Teste manual específico não documentado |
| Estabilidade prolongada | Sem medições quantitativas | Não demonstrada |
| Encapsulamentos físicos e pinagem real | Não implementados nesta etapa | Fora do escopo |

## Exemplo da janela Vista Física

A imagem apresentada na validação exibe **6 componentes, 1 junção e 5 trechos de fio confirmados**. A tabela contém linhas que mencionam `Fixed Voltage-3`, `Ground-4`, `Led-5`, `Node-7`, `Resistor-1` e `Switch-2`. Esses nomes são extraídos do editor; **não equivalem à numeração física de terminais**.

## Conclusão

O usuário confirmou o funcionamento da V3 com a mensagem **“OK TUDO FUCIONANDO”**. A Grade e a Vista Física topológica foram demonstradas pelas imagens. A conclusão é de **aprovação funcional da interface no cenário testado**, não de homologação de uma vista de montagem física real nem de estabilidade prolongada.

## Evidências anexadas

- `../evidencias/01_grade_ativada.png` — grade habilitada;
- `../evidencias/02_grade_desativada.png` — grade desabilitada;
- `../evidencias/03_vista_fisica_topologica.png` — janela com blocos e tabela.
