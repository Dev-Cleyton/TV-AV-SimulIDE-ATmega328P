# Integração e reprodução — SimulIDE UX V3

## Pré-requisitos

- Código-fonte da **mesma base SimulIDE 1.1.0-SR2** utilizada no desenvolvimento.
- Qt **5.12.12** e MinGW **64 bits**; modo **Release**.
- Diretório do projeto local: `G:\Projetos\TV_AV_WORKSPACE\01_SIMULIDE_FONTE`.
- Diretório de compilação local: `G:\Projetos\TV_AV_WORKSPACE\06_BUILD_QT`.

## Integração com a base compatível

Faça backup da árvore-fonte e do executável antes de modificar a instalação. Com o SimulIDE e o Qt Creator fechados, substitua **em conjunto** os quatro arquivos do diretório:

`src/gui/circuitwidget/`

pelos correspondentes em `simulide_ux/fontes/src/gui/circuitwidget/` deste repositório. Esses arquivos substituem os equivalentes da base **exata** usada na auditoria; não é seguro aplicá-los cegamente a outras revisões do SimulIDE. Não altere a árvore de TVs, firmware ou circuitos.

No Qt Creator, abra `G:\Projetos\TV_AV_WORKSPACE\01_SIMULIDE_FONTE\SimulIDE.pro`, selecione **Qt 5.12.12 MinGW 64-bit / Release**, use o `Make` com `-j1`, depois **Build → Run qmake** e **Ctrl+B**.

O executável resultante fica na árvore local `G:\Projetos\TV_AV_WORKSPACE\06_BUILD_QT\executables\SimulIDE_1.1.0-SR2\simulide.exe`.

## Teste de regressão recomendado

1. Abrir circuito simples com componentes conectáveis, conferir laranja/verde no início e final dos fios e em junções T.
2. Acionar **Grade** ao lado da engrenagem, e em seguida `Ctrl+G`.
3. Abrir **Vista Física**, conferir tabela e mapa, acrescentar fio e acionar **Atualizar ligações**.
4. Conferir **Copiar tabela**, cancelar um fio, salvar e reabrir o circuito.
5. Abrir `TV_RGB111_4_TVS_TESTE.sim1` com o firmware RGB111 já conhecido; verificar regressão nas TVs.
6. Avaliar estabilidade por uso continuado, registrando duração e falhas, se existirem.

## Preservação e rollback

O backup local aprovado foi realizado pelos instaladores V1/V2/V3 em `C:\TV_AV_BACKUP_SEGURANCA`. Os backups **não** são parte deste repositório e devem permanecer no seu computador. Para reverter, fechar o SimulIDE/Qt Creator, restaurar o backup correspondente e recompilar a versão anterior. **Não** restaure a partir de código de outra revisão sem validação.

## Escopo da Vista Física

Nesta etapa, a janela representa **conectividade topológica**: componentes, nomes de terminais e trechos de fios. Não substitui esquemas elétricos certificados, datasheets de encapsulamento, distribuição física de pinos, PCB ou documentação de fiação de campo.
