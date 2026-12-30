// The little that the game's C++ needs beneath it when there is no system: memory, sums, numbers as words, and files that live in the page.
#include <cctype>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <memory>
#include <new>
#include <string>
#include <vector>

#define JS(name) __attribute__((import_module("js"), import_name(#name))) extern "C"
JS(sin) double js_sin(double); JS(cos) double js_cos(double); JS(tan) double js_tan(double); JS(asin) double js_asin(double); JS(acos) double js_acos(double); JS(atan) double js_atan(double); JS(atan2) double js_atan2(double, double); JS(exp) double js_exp(double); JS(log) double js_log(double); JS(log2) double js_log2(double); JS(log10) double js_log10(double); JS(pow) double js_pow(double, double); JS(mod) double js_mod(double, double);
JS(num) int js_num(double v, int kind, int places, char* to); JS(keep) void js_keep(const char* name, const void* p, int n); JS(stop) void js_stop(const char* why); JS(log_) void js_say(const char* s);

int errno = 0;

// ---- memory: pieces with their size in front, free ones in lists by size, neighbours joined again when they are let go
namespace {
struct Piece { uint32_t before, size; Piece *next, *back; };        // size: the lowest bit says that it is in use. before: the size of the piece in front
constexpr uint32_t H = 16; Piece* lists[128]; uint32_t some[4]; Piece* last = nullptr; char* top = nullptr; extern "C" char __heap_base;
uint32_t sizeOf(const Piece* p) { return p->size & ~1u; } Piece* after(Piece* p) { return (Piece*)((char*)p + sizeOf(p)); }
int binOf(uint32_t n) { const int b = 31 - __builtin_clz(n); return std::min(127, b * 4 + (int)(n >> (b - 2) & 3)); }
void put(Piece* p) { const int b = binOf(sizeOf(p)); p->next = lists[b]; p->back = nullptr; if (p->next) p->next->back = p; lists[b] = p; some[b >> 5] |= 1u << (b & 31); }
void take(Piece* p) { const int b = binOf(sizeOf(p)); if (p->back) p->back->next = p->next; else lists[b] = p->next; if (p->next) p->next->back = p->back; if (!lists[b]) some[b >> 5] &= ~(1u << (b & 31)); }
Piece* grow(uint32_t need) {
    if (!top) top = (char*)(((uintptr_t)&__heap_base + 15) & ~15u); const uintptr_t end = __builtin_wasm_memory_size(0) * 65536; uintptr_t have = end - (uintptr_t)top; if (have < need + H) { const uint32_t pages = (std::max<uint32_t>(need + H - (uint32_t)have, 1 << 20) + 65535) >> 16; if (__builtin_wasm_memory_grow(0, pages) == (size_t)-1) return nullptr; }
    Piece* p = (Piece*)top; p->before = last ? sizeOf(last) : 0; p->size = need | 1; top += need; last = p; return p;
}
}
extern "C" {
void* malloc(size_t n) {
    if (n > 0x7ffffff0) return nullptr; const uint32_t need = std::max<uint32_t>(32, ((uint32_t)n + H + 15) & ~15u); int b = binOf(need); Piece* p = nullptr; int look = 0; for (Piece* q = lists[b]; q && look < 24; q = q->next, ++look) if (sizeOf(q) >= need) { p = q; break; }
    if (!p) for (++b; b < 128; b = (b | 31) + 1) { const uint32_t m = some[b >> 5] & (~0u << (b & 31)); if (m) { p = lists[(b & ~31) + __builtin_ctz(m)]; break; } } if (!p) { p = grow(need); return p ? (char*)p + H : nullptr; }
    take(p); const uint32_t all = sizeOf(p); if (all - need >= 48) { p->size = need | 1; Piece* r = after(p); r->before = need; r->size = all - need; if (last == p) last = r; else after(r)->before = r->size; put(r); } else p->size = all | 1; return (char*)p + H;
}
void free(void* v) {
    if (!v) return; Piece* p = (Piece*)((char*)v - H); p->size &= ~1u; if (p != last) { Piece* n = after(p); if (!(n->size & 1)) { take(n); p->size += n->size; if (last == n) last = p; } } if (p->before) { Piece* q = (Piece*)((char*)p - p->before); if (!(q->size & 1)) { take(q); q->size += p->size; if (last == p) last = q; p = q; } }
    if (p == last) { top = (char*)p; last = p->before ? (Piece*)((char*)p - p->before) : nullptr; return; } after(p)->before = p->size; put(p);
}
void* calloc(size_t a, size_t b) { void* p = malloc(a * b); if (p) std::memset(p, 0, a * b); return p; }
void* realloc(void* v, size_t n) { if (!v) return malloc(n); const size_t had = sizeOf((Piece*)((char*)v - H)) - H; if (n <= had) return v; void* p = malloc(n); if (p) { std::memcpy(p, v, had); free(v); } return p; }
void* aligned_alloc(size_t, size_t n) { return malloc(n); }
void* memcpy(void* a, const void* b, size_t n) { if (n) __asm__("local.get %0\nlocal.get %1\nlocal.get %2\nmemory.copy 0, 0" : : "r"(a), "r"(b), "r"(n) : "memory"); return a; }
void* memmove(void* a, const void* b, size_t n) { return memcpy(a, b, n); }        // the browser's own copy minds the overlap
void* memset(void* a, int v, size_t n) { if (n) __asm__("local.get %0\nlocal.get %1\nlocal.get %2\nmemory.fill 0" : : "r"(a), "r"(v), "r"(n) : "memory"); return a; }
int memcmp(const void* a, const void* b, size_t n) { const uint8_t *p = (const uint8_t*)a, *q = (const uint8_t*)b; for (; n; --n, ++p, ++q) if (*p != *q) return *p - *q; return 0; }
void* memchr(const void* a, int c, size_t n) { for (const uint8_t* p = (const uint8_t*)a; n; --n, ++p) if (*p == (uint8_t)c) return (void*)p; return nullptr; }
size_t strlen(const char* s) { const char* p = s; while (*p) ++p; return (size_t)(p - s); }
int strcmp(const char* a, const char* b) { while (*a && *a == *b) ++a, ++b; return (uint8_t)*a - (uint8_t)*b; } int strncmp(const char* a, const char* b, size_t n) { for (; n; --n, ++a, ++b) if (*a != *b || !*a) return (uint8_t)*a - (uint8_t)*b; return 0; } char* strchr(const char* s, int c) { for (;; ++s) { if (*s == (char)c) return (char*)s; if (!*s) return nullptr; } }
int isdigit(int c) { return c >= '0' && c <= '9'; } int isupper(int c) { return c >= 'A' && c <= 'Z'; } int islower(int c) { return c >= 'a' && c <= 'z'; } int isalpha(int c) { return isupper(c) || islower(c); } int isalnum(int c) { return isalpha(c) || isdigit(c); } int isspace(int c) { return c == ' ' || (c >= 9 && c <= 13); } int toupper(int c) { return islower(c) ? c - 32 : c; } int tolower(int c) { return isupper(c) ? c + 32 : c; }
int atoi(const char* s) { while (isspace(*s)) ++s; const bool m = *s == '-'; if (m || *s == '+') ++s; int v = 0; while (isdigit(*s)) v = v * 10 + *s++ - '0'; return m ? -v : v; } void abort() { js_stop("stopped"); __builtin_trap(); } int abs(int v) { return v < 0 ? -v : v; } long labs(long v) { return v < 0 ? -v : v; } long long llabs(long long v) { return v < 0 ? -v : v; }

// ---- sums. The ones that are done thousands of times a second are done here, in double and rounded once; the rest are asked of the page.
static double sinK(double r) { const double z = r * r; return r + r * z * (-0.166666666416265235595 + z * (0.0083333293858894631756 + z * (-0.000198393348360966317347 + z * 0.0000027183114939898219064))); }
static double cosK(double r) { const double z = r * r; return 1 + z * (-0.499999997251031003120 + z * (0.0416666233237390631894 + z * (-0.00138867637746099294692 + z * 0.0000243904487962774090654))); }
static float turn(float x, int plus) { const double y = x; if (!(__builtin_fabs(y) < 4e8)) return __builtin_isfinite(y) ? (float)(plus ? js_cos(y) : js_sin(y)) : __builtin_nanf(""); const double k = __builtin_floor(y * 0.63661977236758134308 + 0.5), r = y - k * 1.57079631090164184570 - k * 1.58932547735281966916e-8; const int q = ((int)k + plus) & 3; const double v = q & 1 ? cosK(r) : sinK(r); return (float)(q & 2 ? -v : v); }
float sinf(float x) { return turn(x, 0); } float cosf(float x) { return turn(x, 1); } float tanf(float x) { return (float)js_tan(x); } float asinf(float x) { return (float)js_asin(x); } float acosf(float x) { return (float)js_acos(x); } float atanf(float x) { return (float)js_atan(x); } float atan2f(float y, float x) { return (float)js_atan2(y, x); }
static double two(double x) { if (x > 1100) return __builtin_inf(); if (x < -1100) return 0; const double k = __builtin_floor(x + 0.5), f = (x - k) * 0.69314718055994530942; const double p = 1 + f * (1 + f * (0.5 + f * (1.0 / 6 + f * (1.0 / 24 + f * (1.0 / 120 + f * (1.0 / 720 + f * (1.0 / 5040 + f * (1.0 / 40320)))))))); union { uint64_t i; double d; } a; const int e = (int)k; if (e < -1022) { a.i = (uint64_t)(e + 1023 + 200) << 52; union { uint64_t i; double d; } b; b.i = (uint64_t)(1023 - 200) << 52; return p * a.d * b.d; } if (e > 1023) return __builtin_inf(); a.i = (uint64_t)(e + 1023) << 52; return p * a.d; }
static double ln(double x) { union { double d; uint64_t i; } a{x}; int e = (int)(a.i >> 52) - 1023; a.i = (a.i & 0xfffffffffffffull) | 1023ull << 52; if (a.d > 1.41421356237309504880) { a.d *= 0.5; ++e; } const double s = (a.d - 1) / (a.d + 1), z = s * s; return e * 0.69314718055994530942 + 2 * s * (1 + z * (1.0 / 3 + z * (1.0 / 5 + z * (1.0 / 7 + z * (1.0 / 9 + z * (1.0 / 11 + z * (1.0 / 13 + z / 15))))))); }
float expf(float x) { return x != x ? x : (float)two(x * 1.44269504088896340736); } float exp2f(float x) { return x != x ? x : (float)two(x); } float logf(float x) { return x > 0 && x < __builtin_inff() ? (float)ln(x) : x == 0 ? -__builtin_inff() : x > 0 ? x : __builtin_nanf(""); } float log2f(float x) { return x > 0 && x < __builtin_inff() ? (float)(ln(x) * 1.44269504088896340736) : logf(x); } float log10f(float x) { return x > 0 && x < __builtin_inff() ? (float)(ln(x) * 0.43429448190325182765) : logf(x); }
float powf(float x, float y) { return x > 0 && x < __builtin_inff() && __builtin_fabsf(y) < 1e6f ? (float)two(y * ln(x) * 1.44269504088896340736) : (float)js_pow(x, y); } float tanhf(float x) { if (__builtin_fabsf(x) < 0.02f) { const float z = x * x; return x * (1 - z / 3 + z * z * (2.f / 15)); } if (__builtin_fabsf(x) > 10) return x > 0 ? 1.f : -1.f; const double e = two(x * 2.88539008177792681472); return (float)((e - 1) / (e + 1)); }
float fmodf(float a, float b) { const double x = a, y = __builtin_fabs((double)b); if (!(__builtin_fabs(x) < y * 5e8)) return (float)js_mod(a, b); const double s = __builtin_fabs(x); double r = s - y * __builtin_trunc(s / y); if (r < 0) r += y; if (r >= y) r -= y; return (float)(x < 0 ? -r : r); } float hypotf(float a, float b) { return (float)__builtin_sqrt((double)a * a + (double)b * b); } double hypot(double a, double b) { return __builtin_sqrt(a * a + b * b); }
double sin(double x) { return js_sin(x); } double cos(double x) { return js_cos(x); } double tan(double x) { return js_tan(x); } double asin(double x) { return js_asin(x); } double acos(double x) { return js_acos(x); } double atan(double x) { return js_atan(x); } double atan2(double y, double x) { return js_atan2(y, x); } double exp(double x) { return js_exp(x); } double exp2(double x) { return js_pow(2, x); } double log(double x) { return js_log(x); } double log2(double x) { return js_log2(x); } double log10(double x) { return js_log10(x); } double pow(double a, double b) { return js_pow(a, b); } double fmod(double a, double b) { return js_mod(a, b); }
double round(double x) { return __builtin_copysign(__builtin_floor(__builtin_fabs(x) + 0.49999999999999994), x); } float roundf(float x) { return __builtin_copysignf(__builtin_floorf(__builtin_fabsf(x) + 0.49999997f), x); } long lround(double x) { return (long)round(x); } long lroundf(float x) { return (long)roundf(x); } long long llround(double x) { return (long long)round(x); } long long llroundf(float x) { return (long long)roundf(x); }

// ---- numbers as words, and back
int vsnprintf(char* to, size_t room, const char* f, va_list a) {
    size_t n = 0; auto out = [&](char c) { if (n + 1 < room) to[n] = c; ++n; }; for (; *f; ++f) {
        if (*f != '%') { out(*f); continue; } ++f; if (*f == '%') { out('%'); continue; } bool zero = false, minus = false, plus = false; for (;; ++f) { if (*f == '0') zero = true; else if (*f == '-') minus = true; else if (*f == '+') plus = true; else break; } int wide = 0, places = -1, big = 0; while (isdigit(*f)) wide = wide * 10 + *f++ - '0'; if (*f == '.') { ++f; places = 0; while (isdigit(*f)) places = places * 10 + *f++ - '0'; } while (*f == 'l') ++big, ++f; if (*f == 'z') ++f;
        char b[64]; const char* s = b; int len = 0; switch (*f) {
            case 'd': case 'i': case 'u': case 'x': { unsigned long long v; bool neg = false; if (*f == 'u' || *f == 'x') v = big > 1 ? va_arg(a, unsigned long long) : va_arg(a, unsigned); else { const long long w = big > 1 ? va_arg(a, long long) : va_arg(a, int); neg = w < 0; v = neg ? 0ull - (unsigned long long)w : (unsigned long long)w; } char* e = b + 40; *e = 0; char* p = e; const unsigned base = *f == 'x' ? 16 : 10; do *--p = "0123456789abcdef"[v % base]; while (v /= base); while (zero && !minus && e - p < wide - (neg || plus)) *--p = '0'; if (neg) *--p = '-'; else if (plus) *--p = '+'; s = p; len = (int)(e - p); break; }
            case 'c': b[0] = (char)va_arg(a, int); len = 1; break; case 's': s = va_arg(a, const char*); if (!s) s = ""; while (s[len] && (places < 0 || len < places)) ++len; break; case 'f': case 'g': len = js_num(va_arg(a, double), *f == 'g', places < 0 ? 6 : places, b); break; default: abort(); }
        if (!minus) for (int i = len; i < wide; ++i) out(' '); for (int i = 0; i < len; ++i) out(s[i]); if (minus) for (int i = len; i < wide; ++i) out(' ');
    } if (room) to[std::min(n, room - 1)] = 0; return (int)n;
}
int snprintf(char* to, size_t room, const char* f, ...) { va_list a; va_start(a, f); const int n = vsnprintf(to, room, f, a); va_end(a); return n; }
int printf(const char* f, ...) { char b[512]; va_list a; va_start(a, f); const int n = vsnprintf(b, sizeof b, f, a); va_end(a); js_say(b); return n; }
int sscanf(const char* s, const char* f, ...) {
    va_list a; va_start(a, f); int got = 0; for (; *f; ++f) {
        if (isspace(*f)) { while (isspace(*s)) ++s; continue; } if (*f != '%') { if (*s != *f) break; ++s; continue; } ++f; int wide = 0, big = 0; while (isdigit(*f)) wide = wide * 10 + *f++ - '0'; while (*f == 'l') ++big, ++f; while (isspace(*s)) ++s; if (!*s) break;
        if (*f == 's') { char* o = va_arg(a, char*); int n = 0; while (*s && !isspace(*s) && (!wide || n < wide)) o[n++] = *s++; o[n] = 0; ++got; continue; }
        const char* p = s; bool neg = false; if (*p == '-' || *p == '+') neg = *p++ == '-'; if (!isdigit(*p) && !(*f == 'f' && *p == '.')) break; if (*f == 'd') { unsigned long long v = 0; while (isdigit(*p)) v = v * 10 + (unsigned)(*p++ - '0'); const long long w = neg ? -(long long)v : (long long)v; if (big > 1) *va_arg(a, long long*) = w; else *va_arg(a, int*) = (int)w; }
        else { double v = 0; while (isdigit(*p)) v = v * 10 + (*p++ - '0'); if (*p == '.') { double k = 1; ++p; while (isdigit(*p)) { v = v * 10 + (*p++ - '0'); k *= 10; } v /= k; } if ((*p == 'e' || *p == 'E') && (isdigit(p[1]) || ((p[1] == '-' || p[1] == '+') && isdigit(p[2])))) { ++p; const bool m = *p == '-'; if (!isdigit(*p)) ++p; int e = 0; while (isdigit(*p)) e = std::min(999, e * 10 + (*p++ - '0')); v *= js_pow(10, m ? -e : e); } if (neg) v = -v; if (big) *va_arg(a, double*) = v; else *va_arg(a, float*) = (float)v; }
        s = p; ++got;
    } va_end(a); return got;
}
}

// ---- files: kept here, and by the page
struct File { std::string name; std::vector<uint8_t> d; size_t at = 0; bool write = false; }; static std::vector<File>& files() { static std::vector<File> f; return f; } static File* named(const char* n) { for (File& f : files()) if (f.name == n) return &f; return nullptr; }
extern "C" {
FILE* fopen(const char* n, const char* how) { if (*how == 'w') return new File{n, {}, 0, true}; File* f = named(n); return f ? new File(*f) : nullptr; }
size_t fread(void* to, size_t z, size_t n, FILE* f) { const size_t k = std::min(z * n, f->d.size() - f->at); if (k) std::memcpy(to, f->d.data() + f->at, k); f->at += k; return k / z; }
size_t fwrite(const void* p, size_t z, size_t n, FILE* f) { f->d.insert(f->d.end(), (const uint8_t*)p, (const uint8_t*)p + z * n); return n; }
int fclose(FILE* f) { if (f->write) { if (File* had = named(f->name.c_str())) had->d = f->d; else files().push_back({f->name, f->d}); } delete f; return 0; }
int remove(const char* n) { std::erase_if(files(), [&](const File& f) { return f.name == n; }); js_keep(n, nullptr, -1); return 0; }
int rename(const char* a, const char* b) { File* f = named(a); if (!f) return -1; std::vector<uint8_t> d = std::move(f->d); std::erase_if(files(), [&](const File& q) { return q.name == a || q.name == b; }); js_keep(b, d.data(), (int)d.size()); files().push_back({b, std::move(d)}); return 0; }
__attribute__((export_name("file"))) void file(const char* n, const uint8_t* p, int size) { files().push_back({n, {p, p + size}}); }
__attribute__((export_name("take"))) void* takeRoom(int n) { return malloc((size_t)n); } __attribute__((export_name("give"))) void giveRoom(void* p) { free(p); }
int __cxa_atexit(void (*)(void*), void*, void*) { return 0; } void __cxa_pure_virtual() { abort(); } void* __dso_handle = nullptr;
}

// ---- what the C++ library keeps outside its headers
void* operator new(size_t n) { void* p = malloc(n); if (!p) js_stop("no memory left"); return p; } void* operator new[](size_t n) { return operator new(n); } void* operator new(size_t n, const std::nothrow_t&) noexcept { return malloc(n); } void operator delete(void* p) noexcept { free(p); } void operator delete[](void* p) noexcept { free(p); } void operator delete(void* p, size_t) noexcept { free(p); } void operator delete[](void* p, size_t) noexcept { free(p); } void* operator new(size_t n, std::align_val_t) { return operator new(n); } void operator delete(void* p, std::align_val_t) noexcept { free(p); } void operator delete(void* p, size_t, std::align_val_t) noexcept { free(p); }
_LIBCPP_BEGIN_NAMESPACE_STD
template class basic_string<char>; template string operator+<char, char_traits<char>, allocator<char>>(const char*, const string&);
[[noreturn]] void __libcpp_verbose_abort(const char* f, ...) noexcept { js_stop(f); __builtin_trap(); }
string to_string(int v) { char b[16]; return {b, (size_t)snprintf(b, sizeof b, "%d", v)}; } string to_string(unsigned v) { char b[16]; return {b, (size_t)snprintf(b, sizeof b, "%u", v)}; } string to_string(long v) { return to_string((int)v); } string to_string(unsigned long v) { return to_string((unsigned)v); } string to_string(long long v) { char b[32]; return {b, (size_t)snprintf(b, sizeof b, "%lld", v)}; } string to_string(unsigned long long v) { char b[32]; return {b, (size_t)snprintf(b, sizeof b, "%llu", v)}; }
size_t __next_prime(size_t n) { if (n <= 2) return 2; for (n |= 1;; n += 2) { bool ok = true; for (size_t i = 3; i * i <= n; i += 2) if (n % i == 0) { ok = false; break; } if (ok) return n; } }
__shared_count::~__shared_count() {} __shared_weak_count::~__shared_weak_count() {} void __shared_weak_count::__release_weak() noexcept { if (__shared_weak_owners_-- == 0) __on_zero_shared_weak(); } __shared_weak_count* __shared_weak_count::lock() noexcept { if (__shared_owners_ == -1) return nullptr; ++__shared_owners_; return this; }
const void* __shared_weak_count::__get_deleter(const type_info&) const noexcept { return nullptr; }
_LIBCPP_END_NAMESPACE_STD
namespace std { extern const nothrow_t nothrow; const nothrow_t nothrow{}; }
