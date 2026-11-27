# Checklist de validação para entrega

Marque somente o que efetivamente for testado na **versão publicada**.

- [ ] SimulIDE inicia sem falhas.
- [ ] **TV_AV V7.1** aparece em Saídas → Displays.
- [ ] **TV_AV_V8** aparece em Saídas → Displays.
- [ ] Ambos os componentes podem ser inseridos no mesmo circuito.
- [ ] GND, SYNC e VIDEO aceitam conexão de fios.
- [ ] ATmega328P está configurado para 16 MHz e carrega o HEX correto.
- [ ] Texto do menu aparece legível em 128 × 96.
- [ ] PC0 altera a seleção do menu.
- [ ] PC1 seleciona e retorna.
- [ ] DESENHO funciona.
- [ ] ANIMAR funciona.
- [ ] IMAGENS funciona, se incluído na versão publicada.
- [ ] XADREZ funciona, se incluído na versão publicada; anotar defeitos de renderização se houver.
- [ ] Simulação não apresenta travamento nos testes efetuados.
- [ ] Projeto `.sim1` foi salvo.
- [ ] Capturas de tela foram incluídas.
- [ ] Códigos `.c`, `.cpp`, `.h` reais foram incluídos.
- [ ] Arquivos de licença/copyright originais foram preservados, conforme necessário.
- [ ] Repositório público abre e contém os arquivos esperados.
- [ ] Outro computador/usuário consegue seguir as instruções, ou limitações de reprodução foram documentadas.

## Evidências a salvar

- Uma captura da biblioteca com as duas TVs.
- Uma captura do menu com seleção alterada.
- Uma captura de DESENHO.
- Uma captura de ANIMAR.
- Uma captura de XADREZ (se funcional) ou nota de limitação.
- Resultado da compilação AVR e, se possível, tamanho de Flash/SRAM de `avr-size`.
- Resultado da compilação Qt (quando houver recompilação final).

## Regras de fechamento

Se a V8.2.1 não passar no teste, usar como entrega principal a **versão V8.1 que já foi testada**, e documentar XADREZ como funcionalidade experimental. Evitar novas mudanças perto do horário da entrega.
