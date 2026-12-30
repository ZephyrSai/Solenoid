#pragma once
#define HUGE_VAL __builtin_huge_val()
#define HUGE_VALF __builtin_huge_valf()
#define INFINITY __builtin_inff()
#define NAN __builtin_nanf("")
#define M_PI 3.14159265358979323846
#define FP_NAN 0
#define FP_INFINITE 1
#define FP_ZERO 2
#define FP_SUBNORMAL 3
#define FP_NORMAL 4
typedef float float_t; typedef double double_t;
#ifdef __cplusplus
extern "C" {
#endif
#define ONE(n) float n##f(float); double n(double); long double n##l(long double);
#define TWO(n) float n##f(float, float); double n(double, double); long double n##l(long double, long double);
ONE(sin) ONE(cos) ONE(tan) ONE(asin) ONE(acos) ONE(atan) ONE(sinh) ONE(cosh) ONE(tanh) ONE(asinh) ONE(acosh) ONE(atanh) ONE(exp) ONE(exp2) ONE(expm1) ONE(log) ONE(log2) ONE(log10) ONE(log1p) ONE(logb) ONE(sqrt) ONE(cbrt) ONE(floor) ONE(ceil) ONE(trunc) ONE(round) ONE(rint) ONE(nearbyint) ONE(fabs) ONE(erf) ONE(erfc) ONE(tgamma) ONE(lgamma)
TWO(pow) TWO(fmod) TWO(atan2) TWO(hypot) TWO(fmin) TWO(fmax) TWO(fdim) TWO(copysign) TWO(nextafter) TWO(remainder)
#undef ONE
#undef TWO
float ldexpf(float, int); double ldexp(double, int); long double ldexpl(long double, int); float scalbnf(float, int); double scalbn(double, int); long double scalbnl(long double, int); float scalblnf(float, long); double scalbln(double, long); long double scalblnl(long double, long); float frexpf(float, int*); double frexp(double, int*); long double frexpl(long double, int*); float modff(float, float*); double modf(double, double*); long double modfl(long double, long double*); float fmaf(float, float, float); double fma(double, double, double); long double fmal(long double, long double, long double); float remquof(float, float, int*); double remquo(double, double, int*); long double remquol(long double, long double, int*); float nexttowardf(float, long double); double nexttoward(double, long double); long double nexttowardl(long double, long double);
int ilogbf(float), ilogb(double), ilogbl(long double); long lroundf(float), lround(double), lroundl(long double), lrintf(float), lrint(double), lrintl(long double); long long llroundf(float), llround(double), llroundl(long double), llrintf(float), llrint(double), llrintl(long double); double nan(const char*); float nanf(const char*); long double nanl(const char*);
#ifdef __cplusplus
}
#endif
