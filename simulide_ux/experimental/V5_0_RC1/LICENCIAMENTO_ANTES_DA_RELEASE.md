# Licenciamento — bloqueio antes de distribuir Release

**Atenção:** o site oficial em https://simulide.com/p/ indica **AGPLv3** para o projeto SimulIDE, enquanto o fork **SimulIDE Community Edition** em https://github.com/SimulIDE/SimulIDE indica **GPLv3**. Não presumir que são o mesmo código/licença.

A pasta `simulide_ux/` da V3 contém `LICENSE_GPL-3.0.txt`. **Não assumir que esse arquivo demonstra a licença correta do snapshot 1.1.0-SR2 utilizado.** Antes de publicar uma versão modificada, localizar e verificar `COPYING`, `LICENSE` e documentos de origem do **snapshot exato**, preservar avisos de autoria, listar alterações e cumprir a licença aplicável.

```bash
python /g/Projetos/TV_AV_WORKSPACE/00_AUDITORIA/SIMULIDE_UX_V5_0_RC1_LAYOUT_INTELIGENTE/AUDITAR_LICENCA_ORIGINAL.py
```

Se distribuir executável, disponibilizar o código-fonte correspondente e todas as informações exigidas pela licença (incluindo recursos/dados e dependências redistribuídas pertinentes), além de avisos dos direitos de terceiros. Evite usar nome/logo como se fosse versão oficial; nome sugerido `SimulIDE UX (fork experimental)`.

**Até esclarecer a licença da base, publique somente os trabalhos que estiverem devidamente autorizados e mantenha a release como rascunho.** Esta é uma orientação de engenharia de publicação, não um parecer jurídico.

## Fontes públicas consultadas em 01/12/2026

- Página geral oficial (AGPLv3): https://simulide.com/p/
- Download oficial da linha 1.1.0-SR2 (exibe texto GPLv3): https://simulide.com/p/download110/
- Repositório GitHub antigo SimulIDE/SimulIDE (identifica GPL-3.0): https://github.com/SimulIDE/SimulIDE

Essas referências **não substituem** a leitura do licenciamento no snapshot exato que foi modificado. Até resolver a divergência, não publicar executável ou anunciação de Release estável.
