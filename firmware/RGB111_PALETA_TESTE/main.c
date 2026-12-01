/*
 * TV_AV V8.4 - CORRIDA (substitui XADREZ) - ATmega328P, 16 MHz, 128x96 monocromatico.
 * Preserva temporizacao e interface eletrica validadas na TV_AV V8.1.
 * PB0=SYNC, PB1=VIDEO, PC0=PROXIMO, PC1=OK/VOLTAR, GND comum.
 * DOIS botoes ativos em LOW, pull-up interno habilitado.
 * Protocolo digital experimental; NAO e PAL/NTSC.
 *
 * avr-gcc -mmcu=atmega328p -DF_CPU=16000000UL -Os -std=gnu11 \
 *   -o tv_av_v8_2.elf tv_av_v8_2.c
 * avr-objcopy -O ihex -R .eeprom tv_av_v8_2.elf tv_av_v8_2.hex
 * avr-size -C --mcu=atmega328p tv_av_v8_2.elf
 */
#ifndef F_CPU
#define F_CPU 16000000UL
#endif
#ifdef TV_HOST_TEST
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#define PROGMEM
#define pgm_read_byte(ptr) (*(const uint8_t *)(ptr))
#define _BV(n) (1u<<(n))
enum { PB0=0,PB1=1,PC0=0,PC1=1 };
static uint8_t DDRB, DDRC, PORTB, PORTC, PINC=3;
static void cli(void) {}
static void _delay_us(double d) {(void)d;}
static void _delay_ms(double d) {(void)d;}
#else
#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/pgmspace.h>
#include <util/delay.h>
#include <stdint.h>
#include <string.h>
#endif

#define W 128
#define H 96
#define ROW_BYTES (W/8)
#define SYNC_MASK _BV(PB0)
#define VIDEO_MASK _BV(PB1)
/* Framebuffer: 1536 de 2048 bytes SRAM. Evitar arrays adicionais grandes. */
static uint8_t framebuffer[H][ROW_BYTES];
#define TV_FLIP_X 0  /* Teste de orientacao: nenhum espelhamento no firmware. */
#include "tv_graphics.h"
#include "bitmap_demo.h"

enum { KEY_NEXT=0, KEY_OK=1 };
enum { PAGE_MENU, PAGE_DRAW, PAGE_ANIM, PAGE_RACE, PAGE_BITMAP };
#define MENU_COUNT 4
#define DEBOUNCE_FRAMES 3u
#define LONG_FRAMES 42u

static uint8_t page=PAGE_MENU, menu_item=0;
static uint8_t drawing=0, speed=1, anim_x=8, anim_dir=1, anim_tick=0;
static uint8_t bitmap_mode=0;
/* Jogo de corrida: somente variaveis pequenas, sem tabuleiro SRAM. */
static uint8_t race_lane=1, race_enemy_lane=0;
static int16_t race_enemy_y=-12;
static uint8_t race_alive=3, race_speed=1, race_tick=0, race_dash=0;
static uint8_t race_seed=39, race_over=0;
static uint16_t race_score=0;
static uint8_t stable_keys=3, candidate_keys=3, debounce=0;
static uint8_t held[2]={0,0}, was_long[2]={0,0};
static uint8_t redraw=1;

/* CORRIDA em 3 faixas. PC0 curto = proxima faixa; PC0 longo = faixa
 * anterior; PC1 curto = aumentar velocidade; PC1 longo = menu.
 * Desvie dos carros, ganhe pontos e evite perder as tres vidas.
 * O jogo usa dois botoes e mantem o video digital original PB0/PB1. */
static void race_init(void)
{
    race_lane=1;
    race_enemy_lane=0;
    race_enemy_y=-12;
    race_alive=3;
    race_speed=1;
    race_tick=0;
    race_dash=0;
    race_over=0;
    race_score=0;
}

static int16_t race_center(uint8_t lane)
{
    return (int16_t)(44+20*lane); /* x=44, 64, 84 */
}

static void race_car(int16_t cx, int16_t y, uint8_t enemy)
{
    /* Desenha dois modelos diferentes dentro da faixa de 20 px. */
    if(enemy) {
        tv_fillrect(cx-6,y,13,12,1);
        tv_fillrect(cx-3,y+3,7,4,0);
        tv_pixel(cx-5,y+9,0);
        tv_pixel(cx+5,y+9,0);
    } else {
        tv_rect(cx-6,y,13,13,0);
        tv_fillrect(cx-3,y+3,7,3,1);
        tv_fillrect(cx-4,y+8,9,3,1);
        tv_fillrect(cx-7,y+2,2,4,1);
        tv_fillrect(cx+6,y+2,2,4,1);
    }
}
static void race_num3(int16_t x, int16_t y, uint16_t v)
{
    char s[4];
    v=(uint16_t)(v%1000u);
    s[0]=(char)('0'+v/100u);
    s[1]=(char)('0'+(v/10u)%10u);
    s[2]=(char)('0'+v%10u);
    s[3]='\0';
    text1(x,y,s);
}
static void race_draw(void)
{
    text1(2,2,"CORRIDA");
    text1(49,2,"P"); race_num3(56,2,race_score);
    text1(79,2,"V");
    text1(86,2,race_speed==1?"1":race_speed==2?"2":"3");
    text1(98,2,"L");
    text1(105,2,race_alive==3?"3":race_alive==2?"2":race_alive==1?"1":"0");
    tv_line(1,12,126,12);
    tv_line(32,15,32,95);
    tv_line(96,15,96,95);
    /* Faixas rolando para dar sensacao de movimento. */
    for(int16_t y=(int16_t)(16+race_dash);y<96;y+=14) {
        tv_line(55,y,55,y+5);
        tv_line(75,y,75,y+5);
    }
    if(!race_over) {
        race_car(race_center(race_lane),77,0);
        race_car(race_center(race_enemy_lane),race_enemy_y,1);
    } else {
        tv_text2(46,30,"FIM");
        text1(38,51,"PC0 NOVO");
        text1(38,64,"PC1 VOLT");
    }
    text1(2,18,"<");
    text1(102,22,"PC0");
    text1(102,32,"FAIX");
    text1(102,50,"PC1");
    text1(102,60,"VEL");
}
static void race_step(void)
{
    if(page!=PAGE_RACE || race_over) return;
    /* Altera uma vez a cada 4/3/2 quadros, conforme a velocidade. */
    if(++race_tick < (uint8_t)(5u-race_speed)) return;
    race_tick=0;
    race_dash=(uint8_t)((race_dash+3u)%14u);
    race_enemy_y+=3;
    if(race_enemy_y>=65 && race_enemy_y<=88 && race_enemy_lane==race_lane) {
        if(race_alive) race_alive--;
        if(!race_alive) race_over=1;
        race_enemy_y=-12;
        race_seed=(uint8_t)(race_seed*33u+17u);
        race_enemy_lane=(uint8_t)(race_seed%3u);
    } else if(race_enemy_y>96) {
        if(race_score<999u) race_score++;
        race_enemy_y=-12;
        race_seed=(uint8_t)(race_seed*33u+17u);
        race_enemy_lane=(uint8_t)(race_seed%3u);
    }
    redraw=1;
}

static void draw_scene(void)
{
    text1(4,3,"DESENHOS");
    switch(drawing) {
    case 0:
        tv_rect(10,28,35,26,0);
        tv_fillrect(52,28,30,26,1);
        tv_line(90,28,119,54);
        tv_line(90,54,119,28);
        break;
    case 1:
        circle(34,48,22);
        circle(92,48,18);
        tv_line(34,26,92,66);
        tv_line(34,70,92,30);
        break;
    default:
        tv_rect(8,27,112,48,0);
        tv_text2(21,38,"TV AV");
        break;
    }
    text1(3,85,"PC0:FIG PC1:VOLT");
}
static void animation_draw(void)
{
    text1(4,4,"ANIMACAO");
    tv_fillrect(anim_x,35,18,18,1);
    circle(anim_x+9,44,12);
    tv_line(3,72,124,72);
    text1(4,82,speed==0?"VEL:1 PC0:MUDA":speed==1?"VEL:2 PC0:MUDA":"VEL:3 PC0:MUDA");
}
static void image_draw(void)
{
    text1(4,3,"IMAGENS - BITMAP");
    tv_rect(29,24,70,37,0);
    if(bitmap_mode==0) {
        tv_bitmap_P(32,27,DEMO_W,DEMO_H,demo_bitmap);
        text1(4,73,"IMAGEM DA FLASH");
    } else {
        for(uint8_t y=0;y<DEMO_H;y++)
            for(uint8_t x=0;x<DEMO_W;x++)
                tv_pixel(32+x,27+y,(uint8_t)(((x/8)+(y/8))&1));
        text1(4,73,"GRADE DE TESTE");
    }
    text1(3,87,"PC0:TROCA PC1:VOLT");
}
static void render(void)
{
#ifdef RGB111_PALETA_TESTE
    /* Oito faixas: preto, azul, verde, ciano, vermelho,
       magenta, amarelo, branco (RGB111 000 a 111). */
    tv_clear();
    for(uint8_t band=0; band<8; ++band)
        tv_fillrect(4, (int16_t)(band*12), 120, 10, 1);
    redraw=0;
    return;
#endif

    tv_clear();
    if(page==PAGE_MENU) {
        tv_text2(23,1,"V84 X0");
        tv_line(4,18,123,18);
        tv_text2(22,22,"DESENHO");
        tv_text2(22,40,"ANIMAR");
        tv_text2(22,58,"CORRIDA");
        tv_text2(22,76,"IMAGENS");
        tv_text2(4,(int16_t)(22+18*menu_item),">");
    }
    else if(page==PAGE_DRAW) draw_scene();
    else if(page==PAGE_ANIM) animation_draw();
    else if(page==PAGE_RACE) race_draw();
    else image_draw();
    redraw=0;
}
static void on_short(uint8_t key)
{
    if(page==PAGE_MENU) {
        if(key==KEY_NEXT) menu_item=(uint8_t)((menu_item+1)%MENU_COUNT);
        else {
            page=(uint8_t)(menu_item+1);
            if(page==PAGE_RACE) race_init();
        }
    } else if(page==PAGE_DRAW) {
        if(key==KEY_NEXT) drawing=(uint8_t)((drawing+1)%3);
        else page=PAGE_MENU;
    } else if(page==PAGE_ANIM) {
        if(key==KEY_NEXT) speed=(uint8_t)((speed+1)%3);
        else page=PAGE_MENU;
    } else if(page==PAGE_BITMAP) {
        if(key==KEY_NEXT) bitmap_mode^=1;
        else page=PAGE_MENU;
    } else if(page==PAGE_RACE) {
        if(race_over) {
            if(key==KEY_NEXT) race_init();
            else page=PAGE_MENU;
        } else if(key==KEY_NEXT) {
            race_lane=(uint8_t)((race_lane+1u)%3u);
        } else {
            race_speed=(uint8_t)(race_speed==3u?1u:race_speed+1u);
        }
    }
    redraw=1;
}
static void on_long(uint8_t key)
{
    if(key==KEY_OK) {page=PAGE_MENU;redraw=1;}
    else if(page==PAGE_RACE && !race_over) {
        race_lane=(uint8_t)((race_lane+2u)%3u);
        redraw=1;
    }
}
/* Debounce sem _delay_ms no meio dos sinais de video. */
static void buttons_poll(void)
{
    uint8_t raw=(uint8_t)(PINC & (_BV(PC0)|_BV(PC1)));
    if(raw!=candidate_keys) {candidate_keys=raw;debounce=0;}
    else if(debounce<DEBOUNCE_FRAMES) debounce++;
    if(debounce>=DEBOUNCE_FRAMES && stable_keys!=candidate_keys) {
        uint8_t old=stable_keys;
        stable_keys=candidate_keys;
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
        if(!(stable_keys & (1u<<key)) && !was_long[key]) {
            if(held[key]<LONG_FRAMES) held[key]++;
            if(held[key]==LONG_FRAMES) {was_long[key]=1;on_long(key);}
        }
    }
}
static void animation_step(void)
{
    if(page!=PAGE_ANIM) return;
    if(++anim_tick < (uint8_t)(8-3*speed)) return;
    anim_tick=0;
    if(anim_dir) {
        if(anim_x<108) anim_x+=2;
        else anim_dir=0;
    } else {
        if(anim_x>6) anim_x-=2;
        else anim_dir=1;
    }
    redraw=1;
}

/* TV_AV_RGB experimental: 8 cores RGB111, 1 cor por linha.
 * RGB bits: R=bit2, G=bit1, B=bit0. Sem quadro RGB adicional na SRAM.
 * PB1 envia um pulso codificado apenas enquanto PB0/SYNC esta LOW.
 * As TVs antigas ignoram PB1 nesse intervalo (nao e video ativo). */
static inline uint8_t rgb111_for_line(uint8_t y)
{
#ifdef RGB111_PALETA_TESTE
    return (uint8_t)(y/12u);
#endif

    if(page == PAGE_MENU)
        return y<20 ? 3u : y<40 ? 6u : y<58 ? 5u : y<76 ? 2u : 7u;
    if(page == PAGE_RACE)
        return y<15 ? 7u : y<42 ? 3u : y<76 ? 2u : 6u;
    if(page == PAGE_ANIM)
        return y<28 ? 3u : y<72 ? 6u : 7u;
    if(page == PAGE_DRAW)
        return y<23 ? 5u : y<70 ? 2u : 7u;
    return y<23 ? 3u : y<75 ? 6u : 7u;
}

/* Codigo por largura: t ~ (4*(4+2*rgb)+1) ciclos @ 16 MHz.
 * Aproximadamente 1.0625us + 0.5us * RGB111.
 * Uma unica subida e descida em PB1 durante SYNC baixo. */
static inline void send_rgb111_blank(uint8_t code)
{
#ifdef TV_HOST_TEST
    (void)code;
#else
    uint8_t ticks = (uint8_t)(4u + 2u*(code & 7u));
    __asm__ __volatile__(
        "sbi %[port], 1\n\t" // PB1 HIGH; PB0 continua LOW
        "1: nop\n\t"
        "dec %[ticks]\n\t"
        "brne 1b\n\t"
        "cbi %[port], 1\n\t" // PB1 LOW antes de SYNC subir
        : [ticks] "+r"(ticks)
        : [port] "I" (_SFR_IO_ADDR(PORTB))
        : "cc", "memory"
    );
#endif
}

/* TIMING IDENTICO A V8.1: 8 bits/byte, sequencia AVR constante. */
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
#ifdef TV_HOST_TEST
    (void)bits;
#else
    uint8_t port = SYNC_MASK;
    __asm__ __volatile__(
        PIXEL_ASM PIXEL_ASM PIXEL_ASM PIXEL_ASM
        PIXEL_ASM PIXEL_ASM PIXEL_ASM PIXEL_ASM
        : [bits] "+r"(bits), [port] "+r"(port)
        : [io] "I" (_SFR_IO_ADDR(PORTB))
        : "cc", "memory"
    );
#endif
}
static void tv_send_line(uint8_t y)
{
    PORTB &= (uint8_t)~(SYNC_MASK | VIDEO_MASK);
    _delay_us(0.5); // guarda apos inicio do SYNC
    send_rgb111_blank(rgb111_for_line(y)); // metadado na porcao nao visivel
    _delay_us(0.5); // guarda antes de ativar SYNC
    PORTB |= SYNC_MASK;
    for(uint8_t i=0;i<ROW_BYTES;i++) send_byte(framebuffer[y][i]);
    PORTB &= (uint8_t)~VIDEO_MASK;
    _delay_us(5);
}
int main(void)
{
    DDRB |= SYNC_MASK | VIDEO_MASK;
    PORTB = (uint8_t)((PORTB | SYNC_MASK) & (uint8_t)~VIDEO_MASK);
    DDRC &= (uint8_t)~(_BV(PC0)|_BV(PC1));
    PORTC |= _BV(PC0)|_BV(PC1);
    cli();
    render();
    for(;;) {
        if(redraw) render();
        for(uint8_t y=0;y<H;y++) tv_send_line(y);
        PORTB |= SYNC_MASK;
        PORTB &= (uint8_t)~VIDEO_MASK;
        _delay_ms(2);  /* intervalo de quadro identico a V8.1 */
        buttons_poll();
        animation_step();
        race_step();
    }
}
