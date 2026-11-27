# Publicação rápida no GitHub (Git Bash)

## 1. Preparar os arquivos

Copiar para esta pasta os **arquivos reais** do projeto:

- `componentes/tvav.h`, `tvav.cpp`, `tvav8.h`, `tvav8.cpp` da pasta `src/gui/circuitwidget/components/outputs/displays/`.
- `firmware/` com o último firmware C validado e seus headers; incluir `.hex` se houver.
- `circuitos/` com os circuitos `.sim1` que foram testados.
- `evidencias/` com capturas de testes.
- Manter `README.md`, `docs/` e `.gitignore` do pacote.

Revise o README para que ele não prometa arquivos ausentes ou resultados não testados.

## 2. Criar um repositório público VAZIO pelo site do GitHub

Nome sugerido: `TV-AV-SimulIDE-ATmega328P`. Não criar README no site, porque já existe aqui.

## 3. Executar no Git Bash aberto nesta pasta

```bash
git init
git branch -M main
git status --short
git add .
git status --short
git commit -m "feat: entrega do projeto TV_AV com duas TVs e menu interativo"
git remote add origin https://github.com/SEU_USUARIO/TV-AV-SimulIDE-ATmega328P.git
git push -u origin main
```

**Substitua `SEU_USUARIO` pelo nome verdadeiro da conta.** Se já existir um repositório ou remoto nesta pasta, não execute `git init`/`git remote add` às cegas; confira `git status -sb` e `git remote -v`.

## 4. Verificar

Abrir a URL pública e conferir: README, arquivos `.cpp/.h`, firmware `.c/.h`, `.sim1` e evidências. Se algo faltar, copie e rode `git add . && git commit -m "docs: completa entrega" && git push`.

## Atenção à licença

Não publique uma cópia completa do SimulIDE ou binários modificados sem verificar e cumprir os termos de licença do projeto original. Preserve créditos e avisos obrigatórios.
