# Reprodução técnica

1. Obtenha o snapshot original **SimulIDE 1.1.0-SR2** compatível com estes arquivos.
2. Faça um backup completo da árvore original e do executável antes de modificar.
3. Copie `fontes/src/gui/circuitwidget/{circuit.cpp,circuit.h,circuitwidget.cpp,circuitwidget.h}` para os mesmos caminhos da árvore original.
4. Compile usando Qt 5.12.12, MinGW64, configuração **Release** e `-j1`, conforme o ambiente validado.
5. Abra o SimulIDE e teste Grade, Conexão Inteligente e painel de Conferência de Ligações.
6. O editor nativo é a fonte de verdade para salvar e modificar circuitos `.sim1`. Não confunda a tabela auxiliar com verificação elétrica independente.

Este pacote é um **conjunto de fontes modificados**, não uma cópia completa de todo o projeto.
