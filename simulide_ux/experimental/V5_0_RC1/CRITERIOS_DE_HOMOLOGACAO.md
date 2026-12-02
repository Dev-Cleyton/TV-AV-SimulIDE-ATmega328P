# Critérios de homologação — SimulIDE UX V5 RC1

**Não marcar testes como aprovados sem evidência na execução Windows.**

- [ ] `--check` reconhece `V4_4_VALIDADA`; `--apply` registra backup sob `C:`.
- [ ] Qt Creator compila sem erros e executa a versão V5 RC1.
- [ ] Janela abre sem exceção; **Organizar conexões (beta)** inicialmente ativado.
- [ ] 74HC00 aparece como um componente único com os mesmos nomes de terminais da V4.4.
- [ ] No circuito de teste, quantidade de fios permanece 16; 1 `.package`, 10 símbolos e 0 blocos genéricos.
- [ ] Os fios ficam ortogonais; as caixas não se sobrepõem; cruzamentos remanescentes são examinados visualmente.
- [ ] Desmarcar **Organizar conexões** restaura o layout anterior V4.4, sem alterar a tabela.
- [ ] Clicar num fio na tabela destaca o segmento correspondente em laranja.
- [ ] Zoom, Enquadrar e Ocultar/Mostrar tabela continuam operando.
- [ ] Desmarcar **Usar packages** retorna ao mapa V3; a tabela mantém IDs e contagens.
- [ ] Conexão Inteligente V2 e Grade continuam funcionando no editor.
- [ ] Quatro TVs e seus circuitos/firmwares continuam simulando como na v1.4.0.
- [ ] Testar circuitos vazios, circuitos com poucas conexões, junções em T e mais de um CI.
- [ ] Backup e restauração conferidos (antes de criar tag/release).
- [ ] License/COPYING correspondente ao SimulIDE 1.1.0-SR2 verificado.
