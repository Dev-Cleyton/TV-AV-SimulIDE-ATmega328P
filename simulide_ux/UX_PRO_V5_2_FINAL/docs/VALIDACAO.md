# Homologação e evidências da V5.2

**Confirmado com evidências fornecidas pelo desenvolvedor:**

- O programa compilado executou o painel **SimulIDE UX Pro V5.2 — Conferência de Ligações**.
- O painel exibiu no circuito 74HC00: **11 componentes, 3 junções, 16 fios, 1 `.package`, 10 símbolos automáticos, 0 blocos genéricos**.
- Botões visíveis: Editar no circuito, Localizar fio selecionado, Como editar, Atualizar ligações, Copiar tabela, Mostrar tabela, zoom e Enquadrar.
- O programa continua contendo o modo antigo de layout automático (beta), que foi considerado insuficiente visualmente para substituir o editor nativo.

**Sem comprovação exaustiva pelas capturas:**

- Funcionamento de Localizar fio selecionado (aparece desabilitado, pois nenhum fio foi selecionado).
- Teste de regressão de todos os circuitos das quatro TVs.
- Validação elétrica de todas as ligações apenas pela aparência do desenho auxiliar.
- Empacotamento de executável Windows para distribuição.

**Checklist de encerramento (recomendado):**

1. Confirmar novamente que a V5.2 abre e que o editor nativo continua funcional.
2. Selecionar uma linha da tabela e testar Localizar fio selecionado, se desejar anunciá-lo como homologado.
3. Salvar uma cópia do `.sim1` após mover componente/fio e reabrir.
4. Registrar e preservar o executável de teste local sem disponibilizá-lo como binário oficial.
5. Não declarar montagem física nem roteamento 100% confiável.

Este relatório documenta somente o que foi observado. O encerramento do desenvolvimento não equivale à certificação completa do software.
