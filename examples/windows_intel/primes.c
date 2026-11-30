// The primes below 100 by the sieve of Eratosthenes: a char array as the sieve, an int array with a count for the
// primes (there are fewer primes than LIMIT, so LIMIT places are enough).
// expect-output: 2 3 5 7 11 13 17 19 23 29 31 37 41 43 47 53 59 61 67 71 73 79 83 89 97
// expect-output: 25 primes below 100

unsigned GetStdHandle(int n);
int WriteFile(unsigned h, char *buf, unsigned n, char *written, unsigned ov);

enum { LIMIT = 100 };

char written[4];
char digits[12];
char crossed[LIMIT];        // 1: a multiple of a smaller prime
int primes[LIMIT];          // the primes found, count of them
int count = 0;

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
    for (int i = 2; i < LIMIT; i++) {
        if (crossed[i] == 0) {
            primes[count] = i;
            count++;
            // cross out its multiples, from its square on
            int j = i * i;
            while (j < LIMIT) {
                crossed[j] = 1;
                j += i;
            }
        }
    }
    for (int k = 0; k < count; k++) {
        if (k > 0) print(" ");
        print_int(primes[k]);
    }
    print("\n");
    print_int(count);
    print(" primes below 100\n");
    return 0;
}
