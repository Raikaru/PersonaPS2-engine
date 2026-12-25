/* PS2 libgcc soft-float helpers that read and write the fp-bit struct.
 *
 * Retail routines (decomp names in parentheses): __pack_f at EN_pack_f, __unpack_f at
 * EN_unpack_f, __unpack_d at EN_unpack_d, __fpcmp_parts_d at EN_fpcmp_parts_d. Their fields sit at
 * class +0, sign +4, normal_exp +8, and frac +12 (float) or +16 (double, 64-bit). */
#ifndef P4PC_PS2_FPBIT_H
#define P4PC_PS2_FPBIT_H

#include "ps2e/game_addrs.h"
#include <stddef.h>
#include <stdint.h>
#include "p4pc/align.h"
#include "p4pc/guest.h"

enum {
    P4_FP_SNAN = 0,
    P4_FP_QNAN = 1,
    P4_FP_ZERO = 2,
    P4_FP_NUMBER = 3,
    P4_FP_INF = 4,
};

typedef struct P4FpF {
    int32_t cls;
    int32_t sign;
    int32_t normal_exp;
    uint32_t frac;
} P4FpF;

typedef struct P4FpD {
    int32_t cls;
    int32_t sign;
    int32_t normal_exp;
    uint64_t frac P4_PS2_ALIGN64;
} P4FpD;

_Static_assert(offsetof(P4FpF, normal_exp) == 8, "P4FpF.normal_exp must sit at +8");
_Static_assert(offsetof(P4FpF, frac) == 12, "P4FpF.frac must sit at +12 (__pack_f)");
_Static_assert(sizeof(P4FpF) == 16, "P4FpF must be 16 bytes");
_Static_assert(offsetof(P4FpD, normal_exp) == 8, "P4FpD.normal_exp must sit at +8");
_Static_assert(offsetof(P4FpD, frac) == 16, "P4FpD.frac must sit at +16 (__unpack_d)");
_Static_assert(sizeof(P4FpD) == 24, "P4FpD must be 24 bytes");

/* Retail NaN object at EN_DATA_fpbitNaN, returned by add and mul for INF-INF with opposite signs and
 * for 0 * INF. */
#define P4_FP_NAN_OBJECT ((P4FpD *)P4_G2H(EN_DATA_fpbitNaN))

float EN_pack_f(const P4FpF *fp);              /* __pack_f */
void EN_unpack_f(const float *in, P4FpF *out);   /* __unpack_f */
void EN_unpack_d(const double *in, P4FpD *out);  /* __unpack_d */
int EN_fpcmp_parts_d(const P4FpD *a, const P4FpD *b);  /* __fpcmp_parts_d */
uint64_t EN_pack_d(const P4FpD *fp);           /* __pack_d */
uint64_t EN_make_d(int32_t cls, int32_t sign, int32_t normal_exp, uint64_t frac);
P4FpD *EN_fpadd_parts_d(P4FpD *a, P4FpD *b, P4FpD *out);   /* __add_core */
P4FpD *EN_fpmul_parts_d(P4FpD *a, P4FpD *b, P4FpD *out);   /* __mul_core */
P4FpD *EN_fpdiv_parts_d(P4FpD *a, P4FpD *b);                /* __div_core */
float EN_make_f(int32_t cls, int32_t sign, int32_t normal_exp, uint32_t frac);   /* pack_f wrapper */
uint64_t fptodp(float f);                   /* fptodp */
uint64_t EN_dpadd(uint64_t a, uint64_t b); /* double add wrapper */
uint64_t dpdiv(uint64_t a, uint64_t b);       /* double divide wrapper */
int dpcmp(uint64_t a, uint64_t b);           /* double compare wrapper */
uint64_t litodp(int32_t value);             /* signed word -> double bits */
int32_t dptoli(uint64_t bits);              /* double bits -> saturated word */
uint64_t dpsub(uint64_t a, uint64_t b);    /* dpsub */
uint64_t EN_dpmul(uint64_t a, uint64_t b);    /* double multiply wrapper */
float dptofp(uint64_t bits);                /* dptofp */
uint64_t EN_floatdidf(int64_t value);       /* signed doubleword -> double bits */
uint64_t EN_fixunsdfdi(uint64_t bits);       /* double bits -> unsigned doubleword */
int64_t EN_fixdfdi(uint64_t bits);        /* double bits -> signed doubleword */
uint32_t EN_fixunsdfsi(uint64_t bits);       /* double bits -> unsigned word */

#endif /* P4PC_PS2_FPBIT_H */
