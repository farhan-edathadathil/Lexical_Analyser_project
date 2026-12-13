/* Multi-line comment
   spanning 3 lines
   to verify line counting */
int main()
{
    // Invalid character constants & escapes
    //char c1 = 'ab';
    //char c2 = '';
    //char c3 = 'a
    //char c4 = '\z';
    //char c5 = '\x';
    //char c6 = '\09876';

    // Invalid numeric bases
    //int h1 = 0x;
    //int h2 = 0x1G;
    //int b1 = 0b;
    //int b2 = 0b102;
    //int o1 = 089;

    // Malformed floats & exponents
    //float f1 = 1.2.3;
    //double f2 = 1e+;
    //double f3 = 1.5e;
    //double f4 = 1e2.5;
    //double f5 = 1e2e3;

    // Invalid integer suffixes
    //unsigned long s1 = 100ULLL;
    //long s2 = 075lL;
    //int s3 = 075f;

    // Invalid identifier starting with a digit
    //int 1num = 42;

    // Unclosed string literal
    //char *str = "unclosed string

    // Illegal character
    //int bad = 5 @ 2;

    // Mismatched bracket
    //int arr[5);

    return 0;
}

/* unclosed multi-line comment at EOF