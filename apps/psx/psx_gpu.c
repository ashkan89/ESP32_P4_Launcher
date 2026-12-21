/*
 * PlayStation app: which build of the UNAI GPU renders.
 *
 * build.py builds gpulib_if.cpp (UNAI) three times, each prelinked into one object whose
 * symbols are all local except its renderer_* entry points, renamed with a suffix:
 *   _c   UNAI's C spans, plain RV32IMAFC (any chip; SAVE_DIR/nogpupie)
 *   _v1  + pcsx-esp32's polygon spans (unai_poly.c, unai_poly_*.S) with PIE in the v1.x
 *        encoding (-march .._xesppie), Zba/Zbb as RV32I (compat/zb_v1.inc)
 *   _v3  the same with Zba/Zbb/Zbs and PIE in the v3.x encoding (-march .._zba_zbb_zbs_zcb_xespv)
 * PIE's instructions are the same on both generations, the encodings are not: each copy
 * faults on the other's chips. gpulib (gpu.c, gpu_async.c) calls renderer_*; these forward
 * to the copy psx_gpu_pick() chose before the core starts, as e3d picks its SIMD set.
 */
#include <stdint.h>
#include "papp/papp.h"

struct rearmed_cbs;
struct psx_gpu_screen;

#define RENDERER_FNS(X, s) \
    X(int, renderer_do_cmd_list, (uint32_t *list, int count, uint32_t *ex_regs, int *cycles_sum, \
      int *cycles_last, int *last_cmd), (list, count, ex_regs, cycles_sum, cycles_last, last_cmd), s) \
    X(int, renderer_init, (void), (), s) \
    X(void, renderer_finish, (void), (), s) \
    X(void, renderer_sync_ecmds, (uint32_t *ecmds), (ecmds), s) \
    X(void, renderer_update_caches, (int x, int y, int w, int h, int state_changed), (x, y, w, h, state_changed), s) \
    X(void, renderer_flush_queues, (void), (), s) \
    X(void, renderer_set_interlace, (int enable, int is_odd), (enable, is_odd), s) \
    X(void, renderer_set_field, (int mode, int i480, int d, int reset), (mode, i480, d, reset), s) \
    X(int, renderer_get_field, (void), (), s) \
    X(int, renderer_ilace_rows, (void), (), s) \
    X(void, renderer_set_config, (const struct rearmed_cbs *config), (config), s) \
    X(void, renderer_notify_screen_change, (const struct psx_gpu_screen *screen), (screen), s)

#define DECL(ret, name, params, args, s) ret name##s params;
RENDERER_FNS(DECL, _c)
RENDERER_FNS(DECL, _v1)
RENDERER_FNS(DECL, _v3)

typedef struct {
#define FIELD(ret, name, params, args, s) ret (*name) params;
    RENDERER_FNS(FIELD, )
} renderer_t;

#define ENTRY(ret, name, params, args, s) name##s,
static const renderer_t r_c = { RENDERER_FNS(ENTRY, _c) };
static const renderer_t r_v1 = { RENDERER_FNS(ENTRY, _v1) };
static const renderer_t r_v3 = { RENDERER_FNS(ENTRY, _v3) };

static const renderer_t *r = &r_c;

#define FORWARD(ret, name, params, args, s) ret name params { return r->name args; }
RENDERER_FNS(FORWARD, )

const char *psx_gpu_pick(int chip_rev, int no_pie)
{
    if (no_pie || chip_rev < 0) {
        r = &r_c;
        return "C spans";
    }
    r = chip_rev >= 300 ? &r_v3 : &r_v1;
    return chip_rev >= 300 ? "PIE polygon spans, v3.x encoding" : "PIE polygon spans, v1.x encoding";
}
