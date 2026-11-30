// The factorials 1! .. 10! (recursion) and how to print a number: its digits from the back into a char array.
// expect-output: 1! = 1
// expect-output: 2! = 2
// expect-output: 3! = 6
// expect-output: 4! = 24
// expect-output: 5! = 120
// expect-output: 6! = 720
// expect-output: 7! = 5040
// expect-output: 8! = 40320
// expect-output: 9! = 362880
// expect-output: 10! = 3628800

unsigned GetStdHandle(int n);
int WriteFile(unsigned h, char *buf, unsigned n, char *written, unsigned ov);

char written[4];
char digits[12];

void print(char *s) {
    int n = 0;
    while (s[n] != 0) n++;
    WriteFile(GetStdHandle(-11), s, (unsigned)n, written, 0);
}

void print_int(int n) {
    char *p = digits + 11;
    p[0] = 0;
    int neg = n < 0;
    if (neg) n = -n;
    while (1) {
        p--;
        p[0] = '0' + n % 10;
        n /= 10;
        if (n == 0) break;
    }
    if (neg) {
        p--;
        p[0] = '-';
    }
    print(p);
}

int fact(int n) {
    if (n <= 1) return 1;
    return n * fact(n - 1);
}

int main() {
    for (int i = 1; i < 11; i++) {
        print_int(i);
        print("! = ");
        print_int(fact(i));
        print("\n");
    }
    return 0;
}
