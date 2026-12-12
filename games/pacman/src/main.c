/*
 * PAC-MAN for the NES — first playable implementation.
 * Mapper-0 / CHR-RAM friendly; direct PPU, OAM and APU register access.
 * Controls: D-pad moves, START restarts after win/lose.
 */
typedef unsigned char u8;
typedef unsigned int u16;

#define PPUCTRL   (*(volatile u8*)0x2000)
#define PPUMASK   (*(volatile u8*)0x2001)
#define PPUSTATUS (*(volatile u8*)0x2002)
#define OAMADDR   (*(volatile u8*)0x2003)
#define OAMDATA   (*(volatile u8*)0x2004)
#define PPUSCROLL (*(volatile u8*)0x2005)
#define PPUADDR   (*(volatile u8*)0x2006)
#define PPUDATA   (*(volatile u8*)0x2007)
#define JOY1      (*(volatile u8*)0x4016)
#define DMCCTRL   (*(volatile u8*)0x4010)
#define APUSTATUS (*(volatile u8*)0x4015)

#define W 28
#define H 28
#define LEFT  1
#define RIGHT 2
#define UP    3
#define DOWN  4

static u8 maze[H][W];
static u8 px, py, pdir, wantdir, frame, pellets, state;
static u8 gx[4], gy[4], gd[4], ghomeX[4], ghomeY[4];
static u8 i, x, y, d, joy, oldjoy;
static u8 oam[64];
static u8 tilebuf[16];
static const u8 dx[5] = {0, (u8)-1, 1, 0, 0};
static const u8 dy[5] = {0, 0, 0, (u8)-1, 1};

/* cc65's default NES linker config emits an 8 KiB CHR-ROM bank.
 * Put the tile bytes in the cartridge image, not in attempted PPU writes.
 * Background uses pattern table $0000; sprites use $1000.
 */
#pragma rodata-name ("CHARS")
static const u8 chr_bg[4096] = {
 /* tile 0 blank */ 0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,
 /* tile 1 blue wall */ 255,255,255,255,255,255,255,255, 129,129,129,129,129,129,129,129,
 /* tile 2 pellet */ 0,0,0,0,24,24,0,0, 0,0,0,0,0,0,0,0,
 /* tile 3 power pellet */ 0,0,24,60,60,24,0,0, 0,0,0,0,0,0,0,0,
 /* tile 4 Pac-Man */ 60,126,255,255,255,255,126,60, 0,0,0,0,0,0,0,0,
 /* tile 5 ghost */ 60,126,219,255,255,255,255,219, 0,0,36,36,0,0,0,0,
 /* tile 6 ghost */ 60,126,255,219,255,255,255,219, 0,0,36,36,0,0,0,0,
 /* tile 7 ghost */ 60,126,255,255,219,255,255,219, 0,0,36,36,0,0,0,0
};
static const u8 chr_sprites[4096] = {
 /* tile 0 blank */ 0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,
 /* tile 1 blue wall */ 255,255,255,255,255,255,255,255, 129,129,129,129,129,129,129,129,
 /* tile 2 pellet */ 0,0,0,0,24,24,0,0, 0,0,0,0,0,0,0,0,
 /* tile 3 power pellet */ 0,0,24,60,60,24,0,0, 0,0,0,0,0,0,0,0,
 /* tile 4 Pac-Man */ 60,126,255,255,255,255,126,60, 0,0,0,0,0,0,0,0,
 /* tile 5 ghost */ 60,126,219,255,255,255,255,219, 0,0,36,36,0,0,0,0,
 /* tile 6 ghost */ 60,126,255,219,255,255,255,219, 0,0,36,36,0,0,0,0,
 /* tile 7 ghost */ 60,126,255,255,219,255,255,219, 0,0,36,36,0,0,0,0
};
#pragma rodata-name ("RODATA")

static void wait_vblank(void) { while (!(PPUSTATUS & 0x80)) { } }
static void ppu_addr(u16 a) { PPUADDR = (u8)(a >> 8); PPUADDR = (u8)a; }
static void ppu_write(u16 a, u8 v) { ppu_addr(a); PPUDATA = v; }

static void sound(u8 pitch) {
    /* Short square-wave chirp; no external audio library required. */
    APUSTATUS = 1;
    *(volatile u8*)0x4000 = 0x9F;
    *(volatile u8*)0x4001 = 0x08;
    *(volatile u8*)0x4002 = pitch;
    *(volatile u8*)0x4003 = 0x18;
}

static u8 wall(u8 tx, u8 ty) {
    if (tx >= W || ty >= H) return 1;
    return maze[ty][tx] == '#';
}
static u8 can_move(u8 tx, u8 ty) { return !wall(tx, ty); }

static void make_maze(void) {
    /* A symmetric, arcade-style maze with lanes, chambers and connector gaps. */
    for (y=0; y<H; ++y) for (x=0; x<W; ++x)
        maze[y][x] = (x==0 || y==0 || x==W-1 || y==H-1) ? '#' : '.';

    for (x=2; x<11; ++x) { maze[4][x]='#'; maze[23][x]='#'; }
    for (x=17; x<26; ++x) { maze[4][x]='#'; maze[23][x]='#'; }
    for (y=2; y<10; ++y) { maze[y][4]='#'; maze[y][23]='#'; }
    for (y=18; y<26; ++y) { maze[y][4]='#'; maze[y][23]='#'; }

    for (x=7; x<12; ++x) { maze[8][x]='#'; maze[19][x]='#'; }
    for (x=16; x<21; ++x) { maze[8][x]='#'; maze[19][x]='#'; }
    for (y=9; y<19; ++y) { maze[y][8]='#'; maze[y][19]='#'; }
    for (y=2; y<7; ++y) { maze[y][11]='#'; maze[y][16]='#'; }
    for (y=21; y<26; ++y) { maze[y][11]='#'; maze[y][16]='#'; }

    /* Leave deliberate doorways through each wall section. */
    maze[4][6]='.'; maze[4][21]='.'; maze[23][6]='.'; maze[23][21]='.';
    maze[6][4]='.'; maze[6][23]='.'; maze[21][4]='.'; maze[21][23]='.';
    maze[8][9]='.'; maze[8][18]='.'; maze[19][9]='.'; maze[19][18]='.';
    maze[13][8]='.'; maze[14][8]='.'; maze[13][19]='.'; maze[14][19]='.';
    maze[6][11]='.'; maze[6][16]='.'; maze[21][11]='.'; maze[21][16]='.';
    maze[13][13]=' '; maze[13][14]=' '; maze[14][13]=' '; maze[14][14]=' ';

    /* Spawn/house and tunnels remain traversable. */
    maze[21][13]=' '; maze[21][14]=' '; maze[22][13]=' '; maze[22][14]=' ';
    maze[1][13]='.'; maze[1][14]='.';
    pellets = 0;
    for (y=1; y<H-1; ++y) for (x=1; x<W-1; ++x)
        if (maze[y][x]=='.') ++pellets;
}

static void draw_maze(void) {
    PPUMASK=0;
    wait_vblank();
    ppu_addr(0x2000);
    for (y=0; y<30; ++y) {
        for (x=0; x<32; ++x) {
            u8 t = 0;
            if (x>=2 && x<30 && y>=1 && y<29) {
                u8 c = maze[y-1][x-2];
                if (c=='#') t=1;
                else if (c=='.') t=2;
            }
            PPUDATA=t;
        }
    }
    /* Power pellets at four corners of the open outer lanes. */
    ppu_write(0x2000 + (2*32) + 3, 3);
    ppu_write(0x2000 + (2*32) + 28, 3);
    ppu_write(0x2000 + (25*32) + 3, 3);
    ppu_write(0x2000 + (25*32) + 28, 3);
    /* Attribute table: four palette quadrants; all use palette zero. */
    ppu_addr(0x23C0);
    for (i=0;i<64;++i) PPUDATA=0;
    PPUSCROLL=0; PPUSCROLL=0;
    PPUMASK=0x1E;
}

static void set_palette(void) {
    static const u8 pal[32] = {
      0x0F,0x01,0x30,0x27, 0x0F,0x01,0x30,0x27,
      0x0F,0x01,0x30,0x27, 0x0F,0x01,0x30,0x27,
      0x0F,0x28,0x16,0x30, 0x0F,0x16,0x27,0x30,
      0x0F,0x12,0x22,0x30, 0x0F,0x2A,0x1A,0x30
    };
    ppu_addr(0x3F00);
    for (i=0;i<32;++i) PPUDATA=pal[i];
}

static u8 read_pad(void) {
    u8 v=0, b;
    JOY1=1; JOY1=0;
    for (b=0;b<8;++b) { v >>= 1; if (JOY1 & 1) v |= 0x80; }
    return v;
}

static void put_sprite(u8 n, u8 sx, u8 sy, u8 tile, u8 attr) {
    u8 k=n*4;
    oam[k]=sy; oam[k+1]=tile; oam[k+2]=attr; oam[k+3]=sx;
}
static void hide_sprites(void) {
    for (i=0;i<64;++i) oam[i]=0xF8;
}
static void flush_sprites(void) {
    OAMADDR=0;
    for (i=0;i<64;++i) OAMDATA=oam[i];
}

static void reset_game(void) {
    make_maze();
    px=13; py=21; pdir=LEFT; wantdir=LEFT; frame=0; state=0;
    gx[0]=13; gy[0]=12; gx[1]=14; gy[1]=13;
    gx[2]=12; gy[2]=13; gx[3]=15; gy[3]=13;
    for (i=0;i<4;++i) { gd[i]=UP; ghomeX[i]=(i&1)?26:1; ghomeY[i]=(i&2)?26:1; }
    draw_maze();
}

static u8 reverse_dir(u8 dir) {
    if (dir==LEFT) return RIGHT;
    if (dir==RIGHT) return LEFT;
    if (dir==UP) return DOWN;
    return UP;
}
static u8 distance(u8 ax,u8 ay,u8 bx,u8 by) {
    u8 a=(ax>bx)?ax-bx:bx-ax;
    u8 b=(ay>by)?ay-by:by-ay;
    return a+b;
}
static void player_step(void) {
    u8 nx,ny;
    if (wantdir && can_move((u8)(px+dx[wantdir]),(u8)(py+dy[wantdir]))) pdir=wantdir;
    nx=(u8)(px+dx[pdir]); ny=(u8)(py+dy[pdir]);
    if (can_move(nx,ny)) { px=nx; py=ny; }
    if (maze[py][px]=='.') {
        maze[py][px]=' ';
        ppu_write((u16)(0x2000 + (py+1)*32 + px+2),0);
        if (pellets) --pellets;
        sound(0xB0);
        if (!pellets) state=2;
    }
    if ((px==1 && py==1) || (px==26 && py==1) || (px==1 && py==26) || (px==26 && py==26))
        sound(0x90);
}

static void ghost_step(u8 n) {
    u8 tx=px, ty=py, best=255, choice=gd[n], cand, nx,ny,score;
    u8 k;
    /* Four recognisable targeting styles: direct chase, ambush, vector and scatter/chase. */
    if (n==1) { tx=(u8)(px+dx[pdir]*4); ty=(u8)(py+dy[pdir]*4); }
    else if (n==2) {
        tx=(u8)(px+dx[pdir]*2); ty=(u8)(py+dy[pdir]*2);
        tx=(u8)(tx + (tx>gx[0]?tx-gx[0]:0));
        ty=(u8)(ty + (ty>gy[0]?ty-gy[0]:0));
    } else if (n==3 && distance(gx[n],gy[n],px,py)>8) {
        tx=ghomeX[n]; ty=ghomeY[n];
    }
    /* Periodic scatter targets stop the ghosts behaving as one pack. */
    if ((frame & 127) < 28) { tx=ghomeX[n]; ty=ghomeY[n]; }
    for (k=0;k<4;++k) {
        cand=(u8)(k+1);
        if (cand==reverse_dir(gd[n]) && can_move((u8)(gx[n]+dx[cand]),(u8)(gy[n]+dy[cand]))) continue;
        nx=(u8)(gx[n]+dx[cand]); ny=(u8)(gy[n]+dy[cand]);
        if (!can_move(nx,ny)) continue;
        score=distance(nx,ny,tx,ty);
        if (score<best) { best=score; choice=cand; }
    }
    nx=(u8)(gx[n]+dx[choice]); ny=(u8)(gy[n]+dy[choice]);
    if (can_move(nx,ny)) { gx[n]=nx; gy[n]=ny; gd[n]=choice; }
}

static void draw_sprites(void) {
    hide_sprites();
    put_sprite(0,(u8)(16+px*8),(u8)(8+py*8),4,0);
    for (i=0;i<4;++i)
        put_sprite((u8)(i+1),(u8)(16+gx[i]*8),(u8)(8+gy[i]*8),(u8)(5+(i%3)),(u8)(i<<2));
    flush_sprites();
}

static void check_collisions(void) {
    for (i=0;i<4;++i) {
        if (px==gx[i] && py==gy[i]) { state=1; sound(0xD0); }
    }
}

static void init_hardware(void) {
    PPUCTRL=0; PPUMASK=0; APUSTATUS=0;
    wait_vblank(); wait_vblank();
    set_palette();
    ppu_addr(0x2000);
    for (i=0;i<960;++i) PPUDATA=0;
    ppu_addr(0x23C0);
    for (i=0;i<64;++i) PPUDATA=0;
    hide_sprites(); flush_sprites();
    PPUSCROLL=0; PPUSCROLL=0;
    PPUCTRL=0x00; /* Poll vblank in the main loop; keep NMI disabled. */
    PPUMASK=0x1E; /* show background/sprites including leftmost columns */
}

int main(void) {
    init_hardware();
    reset_game();
    for (;;) {
        wait_vblank();
        joy=read_pad();
        if (joy & 0x10) wantdir=UP;
        else if (joy & 0x20) wantdir=DOWN;
        else if (joy & 0x40) wantdir=LEFT;
        else if (joy & 0x80) wantdir=RIGHT;
        if ((joy & 0x08) && state) reset_game();
        if (!state) {
            ++frame;
            if ((frame % 6)==0) player_step();
            if ((frame % 9)==0) for (i=0;i<4;++i) ghost_step(i);
            check_collisions();
        }
        draw_sprites();
        PPUSCROLL=0; PPUSCROLL=0;
    }
    return 0;
}
