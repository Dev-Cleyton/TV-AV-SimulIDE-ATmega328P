# Instalação e compilação

## Requisitos

- Código-fonte do SimulIDE **1.1.0-SR2** correspondente ao fork usado nos testes.
- Qt **5.12.12**, módulo Widgets e dependências existentes no `SimulIDE.pro`.
- MinGW **7.3.0 x64**, Qt Creator **5.0.2**.
- Compilador AVR-GCC para **ATmega328P a 16 MHz**.

## Componentes de TV

Copiar `tvav.h`, `tvav.cpp`, `tvav8.h`, `tvav8.cpp` para:

```text
src/gui/circuitwidget/components/outputs/displays/
```

Em `src/gui/circuitwidget/itemlibrary.cpp`, adicionar entre os includes:

```cpp
#include "tvav.h"
#include "tvav8.h"
```

Na seção de displays da função `ItemLibrary::loadItems()`, adicionar, sem remover as entradas existentes:

```cpp
addItem( TvAv::libraryItem() );
addItem( TvAv8::libraryItem() );
```

**Atenção:** se essas entradas já existirem no fork, não as duplique.

Abrir `SimulIDE.pro` no Qt Creator e selecionar **Desktop Qt 5.12.12 MinGW 64-bit — Release**. Ao introduzir novos `.cpp`/`.h`, executar **Build → Run qmake**; em seguida **Ctrl+B** (build incremental). Confirmar que aparecem `TV_AV` e `TV_AV_V8` em **Saídas → Displays**.

## Simular

1. Abrir o circuito `.sim1` da pasta `circuitos/` (se incluído), ou montar ATmega328P + TV + dois botões.
2. Carregar no ATmega328P o `.hex` gerado a partir do **firmware validado**.
3. Ajustar o clock do microcontrolador para **16 MHz**.
4. Conectar PB0→SYNC; PB1→VIDEO; GND→GND; PC0 e PC1 a botões que fecham para GND.
5. Iniciar a simulação e verificar imagem e navegação.

## Firmware

Um exemplo de compilação, executado a partir da pasta do `.c`:

```bat
avr-gcc -mmcu=atmega328p -DF_CPU=16000000UL -Os -std=gnu11 -o tv_av.elf SEU_FIRMWARE.c
avr-objcopy -O ihex -R .eeprom tv_av.elf tv_av.hex
avr-size -C --mcu=atmega328p tv_av.elf
```

Se o firmware depende de `.h` auxiliares, mantê-los na mesma pasta. Substituir `SEU_FIRMWARE.c` pelo nome real; não compilar dois arquivos que definam `main()` ao mesmo tempo.

## Limitações

O framebuffer monocromático de 128 × 96 usa 1.536 bytes dos 2.048 bytes de SRAM do ATmega328P. A transmissão é um protocolo digital próprio com dois fios, não uma entrada AV analógica. A simulação pode executar mais lentamente que o tempo real.
