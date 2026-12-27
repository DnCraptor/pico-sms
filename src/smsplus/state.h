#ifndef _STATE_H_
#define _STATE_H_

#include <stdint.h>

/* The file of a save state: this structure, then the VRAM (16 KB), the RAM
   (8 KB) and the cartridge RAM (32 KB).

   It is the same in every build: fields of a fixed size, little-endian, only
   what the console holds.  Never a pointer, never the image of a structure of
   the emulator: both change from build to build.  Tables, bank pointers, the
   tile cache and the picture are made again after loading.

   A new field goes to the end, with a new STATE_VERSION; header_size tells
   the loader how much of the structure the file has. */
#define STATE_MAGIC         "SMSS"
#define STATE_VERSION       (1)

typedef struct __attribute__((packed))
{
    char     magic[4];
    uint16_t version;
    uint16_t header_size;       /* of this structure */
    uint32_t size;              /* of all the parts */

    /* VDP */
    uint8_t  cram[0x40];
    uint8_t  reg[0x10];
    uint8_t  status, latch, pending, buffer, code, limit;
    uint16_t addr;
    int32_t  left;              /* line interrupt counter */

    /* Console */
    uint8_t  fcr[4];            /* cartridge banks */
    uint8_t  paused, save, port_3F, port_F2, irq, psg_mask;

    /* Z80 */
    uint32_t pc, sp, af, bc, de, hl, ix, iy, af2, bc2, de2, hl2;
    uint8_t  r, r2, iff1, iff2, halt, im, i, nmi_state, irq_state;
    int32_t  extra_cycles, after_ei;

    /* SN76489 */
    int32_t  psg_reg[8], psg_last;
    uint32_t psg_rng;
    int32_t  psg_noise_fb, psg_count[4], psg_output[4];
}t_state;

/* The chips fill in and take their fields */
void z80_get_state(t_state *s);         /* z80.c */
void z80_set_state(const t_state *s);
void SN76496_get_state(t_state *s);     /* sn76496.c */
void SN76496_set_state(const t_state *s);

#endif /* _STATE_H_ */
