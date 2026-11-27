/*
 * TV_AV V8.1 - Menu, desenhos, animacao e xadrez (ATmega328P, 16 MHz)
 * SYNC=PB0, VIDEO=PB1, GND comum. Protocolo digital experimental V5.
 *
 * Compilar: avr-gcc -mmcu=atmega328p -DF_CPU=16000000UL -Os
 *           -std=gnu11 -o tv_av_v8_1.elf tv_av_v8_1.c
 *           avr-objcopy -O ihex -R .eeprom tv_av_v6.elf tv_av_v6.hex
 *
 * NOTA: calibrar duracao da linha no Logic Analyzer; nao e PAL/NTSC.
 */
#ifndef F_CPU
#define F_CPU 16000000UL
#endif
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <avr/pgmspace.h>
#include <stdint.h>
#include <string.h>

#define W 128
#define H 96
#define SYNC_MASK _BV(PB0)
#define VIDEO_MASK _BV(PB1)
#define ROW_BYTES (W/8)
static uint8_t framebuffer[H][ROW_BYTES];

/* Fonte 5x7 em flash. Cada byte e uma coluna; bit 0 = linha superior. */
static const uint8_t font[][5] PROGMEM = {
  {0x7E,0x11,0x11,0x11,0x7E}, /* A */
  {0x7F,0x49,0x49,0x49,0x36}, /* B */
  {0x3E,0x41,0x41,0x41,0x22}, /* C */
  {0x7F,0x41,0x41,0x22,0x1C}, /* D */
  {0x7F,0x49,0x49,0x49,0x41}, /* E */
  {0x7F,0x09,0x09,0x09,0x01}, /* F */
  {0x3E,0x41,0x49,0x49,0x7A}, /* G */
  {0x7F,0x08,0x08,0x08,0x7F}, /* H */
  {0x00,0x41,0x7F,0x41,0x00}, /* I */
  {0x20,0x40,0x41,0x3F,0x01}, /* J */
  {0x7F,0x08,0x14,0x22,0x41}, /* K */
  {0x7F,0x40,0x40,0x40,0x40}, /* L */
  {0x7F,0x02,0x0C,0x02,0x7F}, /* M */
  {0x7F,0x04,0x08,0x10,0x7F}, /* N */
  {0x3E,0x41,0x41,0x41,0x3E}, /* O */
  {0x7F,0x09,0x09,0x09,0x06}, /* P */
  {0x3E,0x41,0x51,0x21,0x5E}, /* Q */
  {0x7F,0x09,0x19,0x29,0x46}, /* R */
  {0x46,0x49,0x49,0x49,0x31}, /* S */
  {0x01,0x01,0x7F,0x01,0x01}, /* T */
  {0x3F,0x40,0x40,0x40,0x3F}, /* U */
  {0x1F,0x20,0x40,0x20,0x1F}, /* V */
  {0x7F,0x20,0x18,0x20,0x7F}, /* W */
  {0x63,0x14,0x08,0x14,0x63}, /* X */
  {0x03,0x04,0x78,0x04,0x03}, /* Y */
  {0x61,0x51,0x49,0x45,0x43}, /* Z */
};
static const uint8_t digits[][5] PROGMEM = {
  {0x3E,0x51,0x49,0x45,0x3E}, {0x00,0x42,0x7F,0x40,0x00},
  {0x42,0x61,0x51,0x49,0x46}, {0x21,0x41,0x45,0x4B,0x31},
  {0x18,0x14,0x12,0x7F,0x10}, {0x27,0x45,0x45,0x45,0x39},
  {0x3C,0x4A,0x49,0x49,0x30}, {0x01,0x71,0x09,0x05,0x03},
  {0x36,0x49,0x49,0x49,0x36}, {0x06,0x49,0x49,0x29,0x1E}
};

static void tv_clear(void) { memset(framebuffer, 0, sizeof(framebuffer)); }
static void tv_pixel(int16_t x, int16_t y, uint8_t on)
{
    if (x<0 || x>=W || y<0 || y>=H) return;
    uint8_t mask = (uint8_t)(0x80u >> (x&7));
    if (on) framebuffer[y][x>>3] |= mask;
    else    framebuffer[y][x>>3] &= (uint8_t)~mask;
}
static void tv_rect(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t fill)
{
    for(int16_t yy=y; yy<y+h; ++yy)
        for(int16_t xx=x; xx<x+w; ++xx)
            if(fill || yy==y || yy==y+h-1 || xx==x || xx==x+w-1)
                tv_pixel(xx, yy, 1);
}
static void tv_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
    int16_t dx = x1>x0 ? x1-x0 : x0-x1;
    int16_t sx = x0<x1 ? 1:-1;
    int16_t dy = -(y1>y0 ? y1-y0 : y0-y1);
    int16_t sy = y0<y1 ? 1:-1;
    int16_t err = dx+dy;
    for(;;) {
        tv_pixel(x0,y0,1);
        if(x0==x1 && y0==y1) break;
        int16_t e2 = 2*err;
        if(e2>=dy) { err+=dy; x0+=sx; }
        if(e2<=dx) { err+=dx; y0+=sy; }
    }
}
static uint8_t glyph_col(char c, uint8_t col)
{
    if(c>='a' && c<='z') c -= ('a'-'A');
    if(c>='A' && c<='Z') return pgm_read_byte(&font[c-'A'][col]);
    if(c>='0' && c<='9') return pgm_read_byte(&digits[c-'0'][col]);
    if(c=='>') return (col==0?0x41:(col==1?0x22:(col==2?0x14:(col==3?0x08:0))));
    if(c=='!') return col==2 ? 0x5F : 0;
    if(c=='_') return 0x40;
    if(c=='-') return 0x08;
    if(c==':') return col==2 ? 0x36 : 0;
    return 0;
}
static void tv_text2(int16_t x, int16_t y, const char *s)
{
    while(*s) {
        for(uint8_t col=0; col<5; ++col) {
            uint8_t bits=glyph_col(*s,col);
            for(uint8_t row=0; row<7; ++row) {
                if(bits & (1u<<row)) {
                    tv_pixel(x+2*col,y+2*row,1);
                    tv_pixel(x+2*col+1,y+2*row,1);
                    tv_pixel(x+2*col,y+2*row+1,1);
                    tv_pixel(x+2*col+1,y+2*row+1,1);
                }
            }
        }
        x+=12;
        ++s;
    }
}
/* =============================================================
 * TV_AV V8.1 - interface, graficos, jogos e controles
 * Dois botoes ativos em nivel baixo, pull-up interno.
 * PC0 curto = proximo / alternar; PC0 longo = avancar 8 casas.
 * PC1 curto = entrar / selecionar / voltar; PC1 longo = menu.
 * Debounce e pressao longa medidos em quadros simulados.
 * ============================================================= */
#define KEY_NEXT 0
#define KEY_OK   1
#define LONG_FRAMES 42u
#define DEBOUNCE_FRAMES 3u
#define ANIM_X0 6
#define ANIM_X1 108

typedef enum { PAGE_MENU, PAGE_DRAW, PAGE_ANIM, PAGE_CHESS } Page;
static Page page = PAGE_MENU;
static uint8_t menu_item=0, drawing=0, speed=1;
static uint8_t anim_x=8, anim_dir=1, anim_tick=0;
static uint8_t cursor=0, source=255;
static uint8_t chess[64];
static uint8_t stable_keys=3, candidate_keys=3;
static uint8_t debounce=0;
static uint8_t held[2]={0,0}, was_long[2]={0,0};
static uint8_t redraw=1;

static void text1(int16_t x,int16_t y,const char *s)
{
    while(*s) {
        for(uint8_t c=0;c<5;c++) {
            uint8_t bits=glyph_col(*s,c);
            for(uint8_t r=0;r<7;r++) if(bits&(1u<<r)) tv_pixel(x+c,y+r,1);
        }
        x+=6; s++;
    }
}
static void circle(int16_t cx,int16_t cy,int16_t radius)
{
    int16_t x=radius,y=0,err=1-radius;
    while(x>=y) {
        tv_pixel(cx+x,cy+y,1); tv_pixel(cx+y,cy+x,1);
        tv_pixel(cx-y,cy+x,1); tv_pixel(cx-x,cy+y,1);
        tv_pixel(cx-x,cy-y,1); tv_pixel(cx-y,cy-x,1);
        tv_pixel(cx+y,cy-x,1); tv_pixel(cx+x,cy-y,1);
        y++;
        if(err<0) err+=2*y+1;
        else {x--; err+=2*(y-x)+1;}
    }
}
static void chess_init(void)
{
    memset(chess,0,sizeof(chess));
    const uint8_t back[8]={'R','N','B','Q','K','B','N','R'};
    for(uint8_t x=0;x<8;x++) {
        chess[x]=back[x]; chess[8+x]='P';
        chess[48+x]='p'; chess[56+x]=(uint8_t)(back[x]+32);
    }
    cursor=0; source=255;
}
static void chess_draw(void)
{
    text1(7,4,"XADREZ V8.1");
    /* 8x8 casas de 9x9 px, tabuleiro 72x72 px */
    for(uint8_t y=0;y<8;y++) for(uint8_t x=0;x<8;x++) {
        int16_t sx=28+9*x,sy=18+9*y;
        uint8_t dark=(x+y)&1;
        if(dark) for(uint8_t yy=0;yy<9;yy++)
            for(uint8_t xx=0;xx<9;xx++) tv_pixel(sx+xx,sy+yy,1);
        uint8_t piece=chess[y*8+x];
        if(piece) {
            /* Desenhar caractere em negativo sobre casa clara/escura */
            if(piece>='a' && piece<='z') piece-=32;
            for(uint8_t col=0;col<5;col++) {
                uint8_t bits=glyph_col((char)piece,col);
                for(uint8_t row=0;row<7;row++) {
                    uint8_t ink=(bits>>row)&1u;
                    tv_pixel(sx+2+col,sy+1+row, dark ? !ink : ink);
                }
            }
        }
    }
    uint8_t cx=(uint8_t)(cursor%8), cy=(uint8_t)(cursor/8);
    int16_t x0=28+cx*9,y0=18+cy*9;
    /* Marcador de cursor: inverte contorno para ser visivel em ambas as cores. */
    uint8_t edge=((cx+cy)&1)?0:1;
    for(uint8_t i=0;i<9;i++) {
        tv_pixel(x0+i,y0,edge); tv_pixel(x0+i,y0+8,edge);
        tv_pixel(x0,y0+i,edge); tv_pixel(x0+8,y0+i,edge);
    }
    if(source!=255) {
        int16_t ax=28+(source%8)*9,ay=18+(source/8)*9;
        tv_pixel(ax+4,ay+0,1); tv_pixel(ax+4,ay+8,1);
    }
    text1(6,88,source==255?"OK:PECA":"OK:MOVER");
}
static void render(void)
{
    tv_clear();
    if(page==PAGE_MENU) {
        tv_text2(17,3,"MENU TV");
        tv_line(4,22,123,22);
        tv_text2(22,29,"DESENHO");
        tv_text2(22,49,"ANIMAR");
        tv_text2(22,69,"XADREZ");
        tv_text2(4,29+20*menu_item,">");
    } else if(page==PAGE_DRAW) {
        text1(4,3,"DESENHOS");
        if(drawing==0) {
            tv_rect(10,28,35,26,0); tv_rect(52,28,30,26,1);
            tv_line(90,28,119,54); tv_line(90,54,119,28);
        } else if(drawing==1) {
            circle(34,48,22); circle(92,48,18);
            tv_line(34,26,92,66); tv_line(34,70,92,30);
        } else {
            tv_rect(8,27,112,48,0);
            tv_text2(21,38,"TV AV");
        }
        text1(3,85,"PC0:FIG PC1:VOLT");
    } else if(page==PAGE_ANIM) {
        text1(4,4,"ANIMACAO");
        tv_rect(anim_x,35,18,18,1);
        circle(anim_x+9,44,12);
        tv_line(3,72,124,72);
        text1(4,82,speed==0?"VEL:1 PC0:MUDA":speed==1?"VEL:2 PC0:MUDA":"VEL:3 PC0:MUDA");
    } else chess_draw();
    redraw=0;
}
static void on_short(uint8_t key)
{
    if(page==PAGE_MENU) {
        if(key==KEY_NEXT) menu_item=(uint8_t)((menu_item+1)%3);
        else {
            page=(Page)(menu_item+1);
            if(page==PAGE_CHESS) chess_init();
        }
    } else if(page==PAGE_DRAW) {
        if(key==KEY_NEXT) drawing=(uint8_t)((drawing+1)%3);
        else page=PAGE_MENU;
    } else if(page==PAGE_ANIM) {
        if(key==KEY_NEXT) speed=(uint8_t)((speed+1)%3);
        else page=PAGE_MENU;
    } else { /* xadrez */
        if(key==KEY_NEXT) cursor=(uint8_t)((cursor+1)&63);
        else if(source==255) {
            if(chess[cursor]) source=cursor;
        } else {
            if(source!=cursor) {
                chess[cursor]=chess[source]; chess[source]=0;
            }
            source=255;
        }
    }
    redraw=1;
}
static void on_long(uint8_t key)
{
    if(key==KEY_OK) {page=PAGE_MENU; source=255; redraw=1;}
    else if(page==PAGE_CHESS) {
        cursor=(uint8_t)((cursor+8)&63); redraw=1;
    }
}
/* Um scan por quadro; estabilizacao por 3 quadros e pressao longa.
 * Evento curto acontece ao SOLTAR. Evento longo acontece segurando.
 * Nenhum delay dentro do scan, preservando o sinal de video. */
static void scan_buttons(void)
{
    uint8_t raw=(uint8_t)(PINC&(_BV(PC0)|_BV(PC1)));
    if(raw!=candidate_keys) {candidate_keys=raw; debounce=0;}
    else if(debounce<DEBOUNCE_FRAMES) debounce++;
    if(debounce>=DEBOUNCE_FRAMES && stable_keys!=candidate_keys) {
        uint8_t old=stable_keys; stable_keys=candidate_keys;
        for(uint8_t key=0;key<2;key++) {
            uint8_t bit=(uint8_t)(1u<<key);
            if((old&bit) && !(stable_keys&bit)) {
                held[key]=0; was_long[key]=0;
            } else if(!(old&bit) && (stable_keys&bit)) {
                if(!was_long[key]) on_short(key);
                held[key]=0;
            }
        }
    }
    for(uint8_t key=0;key<2;key++) {
        if(!(stable_keys&(1u<<key)) && !was_long[key]) {
            if(held[key]<LONG_FRAMES) held[key]++;
            if(held[key]==LONG_FRAMES) {
                was_long[key]=1; on_long(key);
            }
        }
    }
}
static void animation_step(void)
{
    if(page!=PAGE_ANIM) return;
    if(++anim_tick < (uint8_t)(8-3*speed)) return;
    anim_tick=0;
    if(anim_dir) {
        if(anim_x<ANIM_X1) anim_x+=2;
        else anim_dir=0;
    } else {
        if(anim_x>ANIM_X0) anim_x-=2;
        else anim_dir=1;
    }
    redraw=1;
}

/*
 * Cada pixel: BST + BLD + OUT + LSL + 8 NOPs = 12 ciclos = 0,75 us.
 * Dezesseis bytes: 96 us mais overhead. Overhead por byte adicional; a linha requer
 * calibracao para 60 us ativos no Logic Analyzer.
 * Port base PB0=1; bit PB1 recebe pixel. Nao usa interrupcoes.
 */
#define PIXEL_ASM \
    "bst %[bits], 7\n\t" \
    "bld %[port], 1\n\t" \
    "out %[io], %[port]\n\t" \
    "lsl %[bits]\n\t" \
    ".rept 8\n\t" \
    "nop\n\t" \
    ".endr\n\t"

static inline void send_byte(uint8_t bits)
{
    uint8_t port = SYNC_MASK;
    __asm__ __volatile__(
        PIXEL_ASM PIXEL_ASM PIXEL_ASM PIXEL_ASM
        PIXEL_ASM PIXEL_ASM PIXEL_ASM PIXEL_ASM
        : [bits] "+r"(bits), [port] "+r"(port)
        : [io] "I" (_SFR_IO_ADDR(PORTB))
        : "cc", "memory"
    );
}
static void tv_send_line(uint8_t y)
{
    PORTB &= (uint8_t)~(SYNC_MASK | VIDEO_MASK);
    _delay_us(4);
    PORTB |= SYNC_MASK;

    for(uint8_t i=0; i<ROW_BYTES; ++i) send_byte(framebuffer[y][i]);
    PORTB &= (uint8_t)~VIDEO_MASK;
    /* Margem de linha. Ajustar apos medir no Logic Analyzer. */
    _delay_us(5);
}
int main(void)
{
    DDRB |= SYNC_MASK | VIDEO_MASK;
    PORTB = (PORTB | SYNC_MASK) & (uint8_t)~VIDEO_MASK;
    DDRC &= (uint8_t)~(_BV(PC0)|_BV(PC1));
    PORTC |= _BV(PC0)|_BV(PC1);
    cli();
    render();
    for(;;) {
        /* Renderizacao ocorre SOMENTE entre quadros. */
        if(redraw) render();
        for(uint8_t y=0; y<H; ++y) tv_send_line(y);
        PORTB |= SYNC_MASK;
        PORTB &= (uint8_t)~VIDEO_MASK;
        _delay_ms(2);
        scan_buttons();
        animation_step();
    }
}
