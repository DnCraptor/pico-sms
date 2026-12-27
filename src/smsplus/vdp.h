
#ifndef _VDP_H_
#define _VDP_H_

/* Display timing (NTSC) */
#define MASTER_CLOCK        (3579545)
#define LINES_PER_FRAME     (262)
#define FRAMES_PER_SECOND   (60)

/* PAL (cart.pal): the lines have the same 227 cycles */
#define MASTER_CLOCK_PAL        (3546893)
#define LINES_PER_FRAME_PAL     (313)
#define FRAMES_PER_SECOND_PAL   (50)

#define CYCLES_PER_LINE     ((MASTER_CLOCK / FRAMES_PER_SECOND) / LINES_PER_FRAME)

/* VDP context */
typedef struct
{
    uint8 vram[0x4000];
    uint8 cram[0x40]; 
    uint8 reg[0x10];  
    uint8 status;     
    uint8 latch;      
    uint8 pending;    
    uint8 buffer;     
    uint8 code;       
    uint16 addr;       
    int ntab;        
    int satb;
    int line;
    int left;
    uint8 limit;
    int height;     /* the lines of the picture: 192 or 224 (vdp_frame_start) */
}t_vdp;

/* Global data */
extern t_vdp vdp;

/* Function prototypes */
void vdp_init(void);
void vdp_reset(void);
void vdp_ctrl_w(int data);
int vdp_ctrl_r(void);
uint8 vdp_vcounter_r(void);
uint8 vdp_hcounter_r(void);
void vdp_data_w(int data);
int vdp_data_r(void);
void vdp_run(void);
void vdp_frame_start(void);

#endif /* _VDP_H_ */

