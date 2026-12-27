/*
    Copyright (C) 1998, 1999, 2000  Charles Mac Donald

    This program is free software; you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation; either version 2 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program; if not, write to the Free Software
    Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
*/

#include "shared.h"
#include "ff.h"


t_bitmap bitmap;
t_cart cart;                
t_snd snd;
t_input input;
//OPLL *opll;

struct
{
    char reg[64];
}ym2413;

void emu_system_init(int rate)
{
    /* Initialize the VDP emulation */
    vdp_init();

    /* Initialize the SMS emulation */
    sms_init();

    /* Initialize the look-up tables and related data */
    render_init();

    /* Enable sound emulation if the sample rate was specified */
    audio_init(rate);

    /* Don't save SRAM by default */
    sms.save = 0;

    /* Clear emulated button state */
    memset(&input, 0, sizeof(t_input));
}

void audio_init(int rate)
{
    /* The buffers are kept: allocated once, not again for every cartridge */
    static signed short int *buffer[2];

    /* Clear sound context */
    memset(&snd, 0, sizeof(t_snd));

    /* Reset logging data */
    snd.log = 0;
    snd.callback = NULL;

    /* Oops.. sound is disabled */
    if(!rate) return;

    /* Sound output: room for a frame of 1/50 s */
    const int size = (rate / FRAMES_PER_SECOND_PAL) * 2;
    if(!buffer[0]) buffer[0] = (signed short int *)malloc(size);
    if(!buffer[1]) buffer[1] = (signed short int *)malloc(size);
    snd.buffer[0] = buffer[0];
    snd.buffer[1] = buffer[1];
    if(!snd.buffer[0] || !snd.buffer[1]) return;
    memset(snd.buffer[0], 0, size);
    memset(snd.buffer[1], 0, size);

    /* YM2413 sound stream */
//    snd.fm_buffer = (signed short int *)malloc(snd.bufsize * 2);
//    if(!snd.fm_buffer) return;
//    memset(snd.fm_buffer, 0, snd.bufsize * 2);

    /* SN76489 sound stream */
//    snd.psg_buffer[0] = (signed short int *)malloc(snd.bufsize * 2);
//    snd.psg_buffer[1] = (signed short int *)malloc(snd.bufsize * 2);
//    if(!snd.psg_buffer[0] || !snd.psg_buffer[1]) return;
//    memset(snd.psg_buffer[0], 0, snd.bufsize * 2);
//    memset(snd.psg_buffer[1], 0, snd.bufsize * 2);

    /* Set up SN76489 emulation */
    SN76496_init(0, MASTER_CLOCK, 255, rate);

    /* Set up YM2413 emulation */
//    OPLL_init(3579545, rate) ;
//    opll = OPLL_new() ;
//    OPLL_reset(opll) ;
//    OPLL_reset_patch(opll,0) ;            /* if use default voice data. */ 

    /* Inform other functions that we can use sound */
    snd.enabled = 1;
    system_set_pal(cart.pal);
}


/* The console's TV system: a PAL one makes 50 frames a second of 313 lines, an
   NTSC one 60 of 262.  A game counts frames: a PAL game is 1.2 times too fast
   on an NTSC console.  May be called between two frames. */
void system_set_pal(int pal)
{
    cart.pal = pal ? 1 : 0;
    if(!snd.enabled) return;
    snd.bufsize = sn[0].SampleRate / (pal ? FRAMES_PER_SECOND_PAL : FRAMES_PER_SECOND);
    SN76496_set_clock(0, pal ? MASTER_CLOCK_PAL : MASTER_CLOCK);
}


void system_shutdown(void)
{
    if(snd.enabled)
    {
//        OPLL_delete(opll);
//        OPLL_close();
    }
}

void system_reset(void)
{
    cpu_reset();
    vdp_reset();
    sms_reset();
    render_reset();
    system_load_sram();
    if(snd.enabled)
    {
//        OPLL_reset(opll) ;
//        OPLL_reset_patch(opll,0) ;            /* if use default voice data. */ 
    }
}

uint8_t __attribute__((aligned(4))) SCREEN[BMP_ROWS][256] = { 0 }; // written by words (render.c)

/* --- Save states (state.h) ------------------------------------------------ */

static int state_write(FIL *f, const void *data, UINT size)
{
    UINT wb = 0;
    return f_write(f, data, size, &wb) == FR_OK && wb == size;
}

static int state_read(FIL *f, void *data, UINT size)
{
    UINT rb = 0;
    return f_read(f, data, size, &rb) == FR_OK && rb == size;
}

static int state_read_at(FIL *f, FSIZE_t offset, void *data, UINT size)
{
    return f_lseek(f, offset) == FR_OK && state_read(f, data, size);
}

#define STATE_SIZE  (sizeof(t_state) + sizeof(vdp.vram) + sizeof(sms.ram) + sizeof(sms.sram))

/* static: a small core0 stack */
static t_state state;

int system_save_state(void *fd)
{
    FIL *f = (FIL *)fd;

    memset(&state, 0, sizeof(state));
    memcpy(state.magic, STATE_MAGIC, sizeof(state.magic));
    state.version = STATE_VERSION;
    state.header_size = sizeof(t_state);
    state.size = STATE_SIZE;

    memcpy(state.cram, vdp.cram, sizeof(state.cram));
    memcpy(state.reg, vdp.reg, sizeof(state.reg));
    state.status = vdp.status;
    state.latch = vdp.latch;
    state.pending = vdp.pending;
    state.buffer = vdp.buffer;
    state.code = vdp.code;
    state.limit = vdp.limit;
    state.addr = vdp.addr;
    state.left = vdp.left;

    memcpy(state.fcr, sms.fcr, sizeof(state.fcr));
    state.paused = sms.paused;
    state.save = sms.save;
    state.port_3F = sms.port_3F;
    state.port_F2 = sms.port_F2;
    state.irq = sms.irq;
    state.psg_mask = sms.psg_mask;

    z80_get_state(&state);
    SN76496_get_state(&state);

    return state_write(f, &state, sizeof(state)) &&
           state_write(f, vdp.vram, sizeof(vdp.vram)) &&
           state_write(f, sms.ram, sizeof(sms.ram)) &&
           state_write(f, sms.sram, sizeof(sms.sram));
}


/* The states of the versions up to 2.2.2: the images of the structures of the
   emulator one after another, with the pointers of the build that wrote them.
   Their layout never changed (32 bits, little-endian).  Only the console's
   data is taken from there. */
#define OLD_VDP         (0)                     /* t_vdp */
#define OLD_SMS         (OLD_VDP + 0x406C)      /* t_sms, a pointer first */
#define OLD_Z80         (OLD_SMS + 0xA010)      /* Z80_Regs, EA, after_EI, flag tables, 16 bank pointers */
#define OLD_SN          (OLD_Z80 + 0x8C + 8 + 5 * 256 + 64 + 64)    /* YM2413 registers before it */
#define OLD_SCREEN      (OLD_SN + 46 * 4)
#define OLD_SIZE        (OLD_SCREEN + 256 * 192 + 4096 + 32768 + 512 + 9)   /* the picture, the tile cache */

static int state_read_old(FIL *f)
{
    uint8 b[12];
    uint32 pair[13];
    int32 n[8];

    memset(&state, 0, sizeof(state));

    if(!state_read_at(f, OLD_VDP + 0x4000, state.cram, 0x40) ||
       !state_read(f, state.reg, 0x10) ||
       !state_read(f, b, 5) ||
       !state_read_at(f, OLD_VDP + 0x4056, &state.addr, 2) ||
       !state_read_at(f, OLD_VDP + 0x4064, &state.left, 4) ||
       !state_read(f, &state.limit, 1)) return 0;
    state.status = b[0];
    state.latch = b[1];
    state.pending = b[2];
    state.buffer = b[3];
    state.code = b[4];

    if(!state_read_at(f, OLD_SMS + 4 + 0xA000, state.fcr, 4) ||
       !state_read(f, b, 8)) return 0;
    state.paused = b[0];
    state.save = b[1];          /* b[2]: country, b[5]: use_fm, set by the firmware */
    state.port_3F = b[3];
    state.port_F2 = b[4];
    state.irq = b[6];
    state.psg_mask = b[7];

    if(!state_read_at(f, OLD_Z80, pair, sizeof(pair)) ||
       !state_read(f, b, 12) ||
       !state_read_at(f, OLD_Z80 + 0x88, n, 3 * 4)) return 0;   /* extra_cycles, EA, after_EI */
    state.pc = pair[1];         /* pair[0]: the previous PC */
    state.sp = pair[2];
    state.af = pair[3];
    state.bc = pair[4];
    state.de = pair[5];
    state.hl = pair[6];
    state.ix = pair[7];
    state.iy = pair[8];
    state.af2 = pair[9];
    state.bc2 = pair[10];
    state.de2 = pair[11];
    state.hl2 = pair[12];
    state.r = b[0];
    state.r2 = b[1];
    state.iff1 = b[2];
    state.iff2 = b[3];
    state.halt = b[4];
    state.im = b[5];
    state.i = b[6];             /* b[7..9]: the daisy chain */
    state.nmi_state = b[10];
    state.irq_state = b[11];
    state.extra_cycles = n[0];
    state.after_ei = n[2];

    /* Channel, SampleRate, UpdateStep, VolTable[16], then Register[8],
       LastRegister, Volume[4], RNG, NoiseFB, Period[4], Count[4], Output[4] */
    if(!state_read_at(f, OLD_SN + 19 * 4, n, 8 * 4)) return 0;
    memcpy(state.psg_reg, n, 8 * 4);
    if(!state_read(f, n, 7 * 4)) return 0;
    state.psg_last = n[0];
    state.psg_rng = n[5];
    state.psg_noise_fb = n[6];
    if(!state_read_at(f, OLD_SN + 38 * 4, n, 8 * 4)) return 0;
    memcpy(state.psg_count, &n[0], 4 * 4);
    memcpy(state.psg_output, &n[4], 4 * 4);
    return 1;
}


int system_load_state(void *fd)
{
    FIL *f = (FIL *)fd;
    const FSIZE_t size = f_size(f);
    FSIZE_t vram, ram, end;
    int i;

    /* Everything is checked before the running game is touched */
    if(!state_read_at(f, 0, &state, sizeof(state))) return 0;
    if(!memcmp(state.magic, STATE_MAGIC, sizeof(state.magic)))
    {
        /* a newer version may have a longer structure, its new fields are left out */
        if(state.header_size < sizeof(t_state) ||
           state.size != STATE_SIZE - sizeof(t_state) + state.header_size ||
           size < state.size) return 0;
        vram = state.header_size;
        ram = vram + sizeof(vdp.vram);
        end = state.size;
    }
    else
    {
        if(size < OLD_SIZE || !state_read_old(f)) return 0;
        vram = OLD_VDP;
        ram = OLD_SMS + 4;
        end = OLD_SIZE;
    }

    if(!state_read_at(f, vram, vdp.vram, sizeof(vdp.vram)) ||
       !state_read_at(f, ram, sms.ram, sizeof(sms.ram)) ||
       !state_read(f, sms.sram, sizeof(sms.sram)) ||
       f_lseek(f, end) != FR_OK)
    {
        /* half of a state: the game starts again */
        system_reset();
        return 0;
    }

    memcpy(vdp.cram, state.cram, sizeof(vdp.cram));
    memcpy(vdp.reg, state.reg, sizeof(vdp.reg));
    vdp.status = state.status;
    vdp.latch = state.latch;
    vdp.pending = state.pending;
    vdp.buffer = state.buffer;
    vdp.code = state.code;
    vdp.limit = state.limit;
    vdp.addr = state.addr;
    vdp.left = state.left;
    vdp.ntab = (vdp.reg[2] << 10) & 0x3800;
    vdp.satb = (vdp.reg[5] << 7) & 0x3F00;

    sms.paused = state.paused;
    sms.port_3F = state.port_3F;
    sms.port_F2 = state.port_F2;
    sms.irq = state.irq;
    sms.psg_mask = state.psg_mask;

    z80_set_state(&state);
    SN76496_set_state(&state);

    /* The banks of the cartridge.  All the registers first: the mapper looks
       at the others while it sets one. */
    memcpy(sms.fcr, state.fcr, sizeof(sms.fcr));
    for(i = 3; i >= 0; i -= 1) sms_mapper_w(i, sms.fcr[i]);
    sms.save = state.save;

    /* The tiles and the colours */
    cache_reset();
    for(i = 0; i < PALETTE_SIZE; i += 1) palette_sync(i);
    return 1;
}

void ym2413_write(int chip, int offset, int data)
{
//    static uint8 latch = 0;
//    if(offset & 1)
//        OPLL_writeReg(opll, latch, data);
//    else
//        latch = data;
}
