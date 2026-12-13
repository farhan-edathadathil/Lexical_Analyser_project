//#include "custom.h"
#define MAX 100
#define ADD(a, b) \
    ((a) + (b))

int sum_all(int count, ...);

int main()
{
    // Tricky escaped backslash right before closing quote
    char *path = "C:\\Users\\test\\";
    char *empty = "";

    // Keyword-like identifiers and underscores
    int int_val = 0;
    int for1 = 1;
    int sizeof_arr = 2;
    int _ = 3, __tmp = 4;

    // Integer suffixes & scientific floats
    unsigned long u1 = 100UL;
    unsigned long long u2 = 0xFFULL;
    int zero = 0;
    double d1 = 1e5;
    double d2 = 1.5e-3;
    double d3 = .5E+2;
    long double d4 = 3.14L;

    // Ternary operator and label colon
    int res = (for1 > 0) ? u1 : zero;

    // Tricky multi-line comments (check line count after this!)
    /***/
    /* a * b ** c **/
    /*
       line A
       line B
       kcjdnckn
       kmskcmkm
       kmk


    */
    // Single-line comment at EOF without newline
    return res;
    /* multi-line comment
   spanning 3 lines
   to test line counting */
    //int a = 0x;          // hex prefix with no digits
    //int b = 0b;          // binary prefix with no digits
    float c = 12.3; 
    //float h=0xfa2p;      // exponent with no digits
    //int d = 100ULLL;     // invalid integer suffix
    //char e = '\z';       // invalid escape sequence
    //char f = '\x';       // hex escape with no digits
    //int g = 5 @ 2;       // illegal character
} // eof comment