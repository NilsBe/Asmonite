// FizzBuzz: 1 to 20, Fizz for multiples of 3, Buzz for multiples of 5, FizzBuzz for both; if, else if, else.
// expect-output: 1 2 Fizz 4 Buzz Fizz 7 8 Fizz Buzz 11 Fizz 13 14 FizzBuzz 16 17 Fizz 19 Buzz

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
    while (1) {
        p--;
        p[0] = '0' + n % 10;
        n /= 10;
        if (n == 0) break;
    }
    print(p);
}

int main() {
    for (int i = 1; i < 21; i++) {
        if (i > 1) print(" ");
        if (i % 15 == 0) print("FizzBuzz");
        else if (i % 3 == 0) print("Fizz");
        else if (i % 5 == 0) print("Buzz");
        else print_int(i);
    }
    print("\n");
    return 0;
}
