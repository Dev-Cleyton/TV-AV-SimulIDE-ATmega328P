#ifndef TV_GRAPHICS_V82_H
#define TV_GRAPHICS_V82_H
/* Biblioteca grafica da TV_AV 128x96: um byte por grupo de 8 pixels. */
#ifndef TV_FLIP_X
#define TV_FLIP_X 0  /* 1 corrige espelhamento observado; use 0 se invertido. */

#endif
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
    if(TV_FLIP_X) x = (W-1)-x;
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
    if(c=='<') return col==0?0x08:(col==1?0x14:(col==2?0x22:(col==3?0x41:0)));
    if(c=='!') return col==2 ? 0x5F : 0;
    if(c=='_') return 0x40;
    if(c=='-') return 0x08;
    if(c=='.') return col==2 ? 0x40 : 0;
    if(c=='/') return (uint8_t)(0x40u >> col);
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

/* Funcoes de desenho reutilizaveis. Cores: 0=preto, 1=branco. */
static void tv_fillrect(int16_t x,int16_t y,int16_t w,int16_t h,uint8_t on)
{
    if(w<=0 || h<=0) return;
    for(int16_t yy=y; yy<y+h; ++yy)
        for(int16_t xx=x; xx<x+w; ++xx)
            tv_pixel(xx,yy,on);
}
static void tv_bitmap_P(int16_t x,int16_t y,uint8_t w,uint8_t h,const uint8_t* bytes)
{
    uint8_t stride=(uint8_t)((w+7u)/8u);
    for(uint8_t r=0; r<h; ++r)
        for(uint8_t c=0; c<w; ++c) {
            uint16_t pos=(uint16_t)r*stride+(c>>3);
            uint8_t b=pgm_read_byte(bytes+pos);
            tv_pixel(x+c,y+r,(b & (uint8_t)(0x80u>>(c&7)))!=0);
        }
}

static void text1(int16_t x,int16_t y,const char* s)
{
    while(*s) {
        for(uint8_t c=0;c<5;c++) {
            uint8_t bits=glyph_col(*s,c);
            for(uint8_t r=0;r<7;r++) if(bits&(1u<<r)) tv_pixel(x+c,y+r,1);
        }
        x+=6;
        ++s;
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
        else {x--;err+=2*(y-x)+1;}
    }
}

#endif
