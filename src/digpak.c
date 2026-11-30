/*
 * digpak.c - John Ratcliff's DIGPAK (The Audio Solution, 1992), the game's
 * digitized sound driver, answered on INT 66h.
 *
 * The game loads SOUNDRV.COM into its heap, checks its "DIGPAK" signature and
 * far-calls its init entry (machine.c answers that "loaded"), then plays every
 * voice clip through INT 66h. Its clips are 8-bit unsigned PCM at the rate in
 * the sound structure; they are mixed here at the output rate, as the card's
 * DMA would play them. Functions (Ralf Brown's list, the DIGPAK API doc):
 *
 *   688h DigPlay, 68Bh DigPlay2, 694h  play DS:SI's SNDSTRUC: far sound,
 *        word length, far IsPlaying flag, word frequency
 *   689h status (AX playing, DX looping, BX version*100)
 *   68Ah massage (nothing to do: raw 8-bit unsigned is the format)
 *   68Ch capabilities: background playback, any frequency
 *   68Eh set the completion callback (BX offset, DX segment, called with DS),
 *        691h report it (AX offset, DX segment, BX DS)
 *
 * The game's CheckIn reads the INT 66h vector and wants "KERN" 6 bytes before
 * the handler, as in the real driver; dos.c puts it there.
 *   68Fh stop, 697h stereo pan (not supported: AX 0)
 *
 * Why not lift SOUNDRV.COM as code (codeblob16, as SQ1's drivers are): the
 * drivers are loaded at a different paragraph each run and called through
 * two normalizations of one address, which a captured blob bound to one
 * segment cannot follow, and the API is these few calls.
 */
#include "machine.h"

static struct {
    uint32_t data, len, flag;           /* linear: the clip, its length, IsPlaying */
    double pos, step;
    int playing, done;
    uint16_t cb_seg, cb_off, cb_ds;     /* completion callback */
} dp;

static uint32_t far_at(uint32_t a)      /* a far pointer stored at linear a, as linear */
{
    uint8_t *m = g_cpu.mem;
    return (((uint32_t)(m[a + 2] | m[a + 3] << 8) << 4) + (m[a] | m[a + 1] << 8)) & 0xFFFFF;
}

static void set_flag(uint16_t v)
{
    if (dp.flag) { g_cpu.mem[dp.flag] = (uint8_t)v; g_cpu.mem[dp.flag + 1] = (uint8_t)(v >> 8); }
}

static void play(CPU *c)
{
    uint32_t s = seg_off(c->ds, c->si);
    uint8_t *m = g_cpu.mem;
    unsigned freq = m[s + 10] | m[s + 11] << 8;
    set_flag(0);                        /* a clip cut short is no longer playing */
    dp.data = far_at(s);
    dp.len = m[s + 4] | m[s + 5] << 8;
    dp.flag = far_at(s + 6);
    dp.step = (double)(freq ? freq : 11025) / AUDIO_RATE;
    dp.pos = 0;
    dp.playing = dp.len > 0;
    dp.done = 0;
    set_flag(dp.playing);
    static int logged;
    if (logged++ < 40 || g_opt.trace) fprintf(stderr, "[snd] play %05X len %u at %u Hz\n", dp.data, dp.len, freq);
}

void digpak_int66(CPU *c)
{
    static int calls;
    if (getenv("MIM_SNDLOG") && calls++ < 400) fprintf(stderr, "[snd] INT 66h AX=%04X BX=%04X CX=%04X DX=%04X DS:SI=%04X:%04X\n", c->ax, c->bx, c->cx, c->dx, c->ds, c->si);
    switch (c->ax) {
    case 0x688: case 0x68B: case 0x694: play(c); c->ax = 0; break;
    case 0x689: c->ax = (uint16_t)dp.playing; c->dx = 0; c->bx = 310; break;
    case 0x68A: break;
    case 0x68C: c->ax = 1; c->dx = 0; break;
    case 0x68E: dp.cb_off = c->bx; dp.cb_seg = c->dx; dp.cb_ds = c->ds; break;   /* BX offset, DX segment */
    case 0x691: c->ax = dp.cb_off; c->dx = dp.cb_seg; c->bx = dp.cb_ds; break;
    case 0x68F: if (dp.playing) set_flag(0); dp.playing = 0; break;
    case 0x697: c->ax = 0; break;
    default: fprintf(stderr, "[snd] INT 66h AX=%04X: not modelled\n", c->ax); c->ax = 0; break;
    }
}

/* One output sample of the playing clip (audio.c's mixer, at AUDIO_RATE). */
int digpak_sample(void)
{
    if (!dp.playing) return 0;
    uint32_t i = (uint32_t)dp.pos;
    if (i >= dp.len) {
        dp.playing = 0; dp.done = 1; set_flag(0);
        return 0;
    }
    dp.pos += dp.step;
    return (g_cpu.mem[(dp.data + i) & 0xFFFFF] - 128) * 96;
}

/* From the timer tick, as the card's end-of-block IRQ would: the callback. */
void digpak_deliver(CPU *c)
{
    if (!dp.done) return;
    dp.done = 0;
    if (!dp.cb_seg && !dp.cb_off) return;
    CPU save = *c;
    c->ds = dp.cb_ds;
    push16(c, 0); push16(c, 0xFFFF);
    dispatch_far(c, dp.cb_seg, dp.cb_off);
    *c = save;
}
