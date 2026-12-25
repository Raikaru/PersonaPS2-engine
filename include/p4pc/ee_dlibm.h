#ifndef P4PC_EE_DLIBM_H
#define P4PC_EE_DLIBM_H

#include "ps2e/game_addrs.h"
#include <stdint.h>

/* The retail soft-double ABI passes the bit pattern in one 64-bit GPR. */
uint64_t EN_dacos(uint64_t x);              /* acos */
uint64_t EN_dlog(uint64_t x);              /* log */
uint64_t EN_dlog10(uint64_t x);              /* log10 */
uint64_t EN_dpow(uint64_t x, uint64_t y);  /* pow */
uint64_t EN_dsqrt(uint64_t x);              /* sqrt */
#include "p4pc/ee_dfloat.h"


#endif
