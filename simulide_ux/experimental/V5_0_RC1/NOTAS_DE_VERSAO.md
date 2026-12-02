# SimulIDE UX V5.0 RC1 — Release candidate (não publicada)

Base: SimulIDE 1.1.0-SR2, com atualizações cumulativas SimulIDE UX V3 a V4.4.

## Novidades

1. **Organização automática:** redistribui blocos gráficos por grupos e conexões, com ordenação iterativa por vizinhos, preservando os IDs de todos os terminais.
2. **Fios ortogonais:** segmentação visual horizontal/vertical; quando o lado do terminal impede um corredor direto, a rota desvia acima das caixas.
3. **Comparação em um clique:** opção *Organizar conexões (beta)* alterna entre novo layout e grade anterior; o modo V3 segue disponível.
4. **Localização do fio:** clicar numa linha da tabela destaca em laranja o fio com o mesmo UID no diagrama.
5. **Navegação preservada:** zoom +/−, Ctrl+roda, Enquadrar, 100%, ocultar/mostrar tabela.

## Limites declarados

- Algoritmo heurístico: não resolve o problema geral de roteamento, não garante ausência de cruzamentos e ainda aplica limites de 48 elementos/180 trechos visíveis.
- Coordenadas de `.package` e símbolos genéricos não equivalem a pinagem/encapsulamento físico certificado.
- Modificação restrita ao editor (`circuitwidget.cpp`); nenhuma lógica elétrica ou das TVs alterada.
- RC1 foi observada em execução no Windows nas capturas de 1º de dezembro de 2026 (horário de Brasília). A homologação continua parcial: destaque do fio na tabela, testes com outros circuitos, distribuição do executável e licença do snapshot exato permanecem pendentes.
