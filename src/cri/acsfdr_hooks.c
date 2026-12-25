/* SPDX-License-Identifier: LicenseRef-reconstructed */
/* ACSFDR fader setters (retail EN_acsFdrSetCurve, EN_acsFdrSetStartHook, EN_acsFdrSetEndHook). Fader layout: see acs.c. */
#include "ps2e/game_addrs.h"
#include <stdint.h>

#define HW32(p, off) (*(uint32_t *)((uint8_t *)(p) + (off)))

/* EN_acsFdrSetCurve: the fade curve byte (+0x18): 1 logarithmic, anything else power. */
void EN_acsFdrSetCurve(uint8_t *f, int32_t curve)
{
    f[0x18] = (uint8_t)curve;
}

/* EN_acsFdrSetStartHook: the fade-start hook: function +0x2c, argument +0x30, event +0x34 (func_005320b8 calls it). */
void EN_acsFdrSetStartHook(uint8_t *f, uint32_t fn, uint32_t obj, uint32_t ev)
{
    HW32(f, 0x34) = ev;
    HW32(f, 0x2c) = fn;
    HW32(f, 0x30) = obj;
}

/* EN_acsFdrSetEndHook: the fade-end hook: function +0x38, argument +0x3c, event +0x40 (func_005320e8 calls it). */
void EN_acsFdrSetEndHook(uint8_t *f, uint32_t fn, uint32_t obj, uint32_t ev)
{
    HW32(f, 0x40) = ev;
    HW32(f, 0x38) = fn;
    HW32(f, 0x3c) = obj;
}
