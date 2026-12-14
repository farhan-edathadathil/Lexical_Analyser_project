/* =========================================================
   1. Preprocessor Directives & Multi-line Comments
   ========================================================= */
#include <stdio.h>
    //#include "local_header.h"
#define LIMIT 100
#define MAX_OF(a, b) \
    ((a) > (b) ? (a) : (b))

#ifndef ENABLED
#define ENABLED 1
#endif

/* =========================================================
   2. Type Definitions: struct, union, enum, typedef, extern
   ========================================================= */
typedef unsigned long ulong_t;

enum Status { OK = 0, ERR = 1 };

union Data {
    int i;
    float f;
};

struct Node {
    int val;
    unsigned int flag : 1;   // bit-field colon
    struct Node *next;
};

extern int variadic_fn(const char *fmt, ...);

static void helper(void)
{
    volatile int hw_reg = 0;
    hw_reg = ~hw_reg;
}

int main(void)
{
    /* =====================================================
       3. Identifiers & Storage/Type Keywords
       ===================================================== */
    auto int int_val = 0;          // keyword-like identifier
    register int for1 = 1;
    signed short sh = -2;
    unsigned int _ = 3, __tmp = 4;
    const int sizeof_arr = 5;
    int arr[4] = {10, 20, 30, 40};

    /* =====================================================
       4. Integer Constants (Dec, Oct, Hex, Bin + Suffixes)
       ===================================================== */
    int d_zero = 0;
    unsigned int d_u = 42U;
    long d_l = 100L;
    unsigned long d_ul = 100UL;
    unsigned long d_lu = 100LU;
    long long d_ll = 100LL;
    unsigned long long d_ull = 100ULL;
    unsigned long long d_llu = 100LLU;

    int o_zero = 00;
    //int o_val = 075f;
    unsigned long o_ul = 075UL;
    unsigned long long o_ull = 075ULL;

    int h_zero = 0x0;
    int h_val = 0x1F;
    unsigned int h_upper = 0XdeadBEEFU;
    unsigned long long h_ull = 0xFFULL;
    int h_e_digit = 0x1e5;         // 'e' is hex digit, Int Constant
    int h_minus = 0x1ep-5;         
    int b_zero = 0b0;
    int b_val = 0b1010;
    unsigned long b_ul = 0B1101UL;

    /* =====================================================
       5. Floating-Point Constants (Dots, Exponents, Suffixes)
       ===================================================== */
    float f1 = 3.14e7f;
    float f2 = 3.14F;
    float f3 = 5;
    float f4 = .867;
    double f5 = 089.5;             // leading 0 -> decimal float
    double f6 = 089e2;             // leading 0 + e -> decimal float
    double f7 = 1e5;
    double f8 = 1E5;
    double f9 = 1.5e-3;
    double f10 = .5E+2;
    float f11 = 1.5e+2f;
    long double f12 = 3.14L;
    long double f13 = 2.5e-1l;

    /* =====================================================
       6. Character Constants & Escape Sequences
       ===================================================== */
    char c_plain = 'A';
    char c_space = ' ';
    char c_nl = '\n';
    char c_tab = '\t';
    char c_cr = '\r';
    char c_bs = '\b';
    char c_bell = '\a';
    char c_ff = '\f';
    char c_vt = '\v';
    char c_slash = '\\';
    char c_sq = '\'';
    char c_dq = '\"';
    char c_qm = '\?';
    char c_null = '\0';
    char c_oct1 = '\7';
    char c_oct3 = '\377';
    char c_hex1 = '\xA';
    char c_hex2 = '\x7F';

    /* =====================================================
       7. String Literals & Embedded Edge Cases
       ===================================================== */
    char *s_empty = "";
    char *s_url = "http://example.com";
    char *s_fake_cmt = "/* not a comment */";
    char *s_quotes = "say \"hi\"";
    char *s_path = "C:\\Users\\test\\";
    char *s_escapes = "oct:\101 hex:\x8Fjj\n\t";

    /* =====================================================
       8. All Operators (1-, 2-, 3-char & Chained Unary)
       ===================================================== */
    int a = 10, b = 3, x = 0;
    int *p = &a;
    int **pp = &p;

    // Arithmetic & unary
    x = a + b - a * b / 2 % 3;
    x = +!~-a;                     // chained unary: =, +, !, ~, -
    x = **pp;                      // chained dereference: *, *
    x = a+++b;                     // maximal munch: a, ++, +, b
    x--;
    ++x;

    // Bitwise & shift
    x = (a & b) | (a ^ b) | (~a);
    x = (a << 2) >> 1;

    // All compound assignments (including 3-char <<= and >>=)
    x += 1;
    x -= 1;
    x *= 2;
    x /= 2;
    x %= 3;
    x &= ~b;                       // &= followed by unary ~
    x |= 1;
    x ^= 2;
    x <<= 2;
    x >>= 1;

    // Relational, logical, ternary, comma, sizeof
    int cmp = (a == b) || (a != b) && (a < b) || (a > b) || (a <= b) || (a >= b);
    int res = (cmp && !d_zero) ? a : b;
    x = (a = 1, b = 2);
    ulong_t sz = sizeof(arr);

    // Member access (. and ->)
    struct Node n = { 1, 1, NULL };
    struct Node *np = &n;
    n.val = np->val;

    /* =====================================================
       9. Control Flow Keywords (if/else/for/while/do/switch/goto)
       ===================================================== */
    if (res > 0) {
        for (int i = 0; i < 4; i++) {
            if (i == 1) continue;
            if (i == 3) break;
        }
    } else {
        while (a > 0) {
            a--;
        }
    }

    do {
        b--;
    } while (b > 0);

    switch (n.val) {
        case 1:
            goto done;
        default:
            break;
    }

    /* =====================================================
       10. Tricky Comments (Adjacent & Multi-Star)
       ===================================================== */
    int cmt_test = a/*inline*/+b;
    /***/
    /* a * b ** c **/

done:
    helper();
    return 0;
} // EOF comment without trailing newline