// Working with text: a char * walks through a string, a char array holds a new one (backwards, in capitals).
// expect-output: Hello, cBelle!
// expect-output: !elleBc ,olleH
// expect-output: HELLO, CBELLE!
// expect-output: 14 characters, 4 vowels

unsigned GetStdHandle(int n);
int WriteFile(unsigned h, char *buf, unsigned n, char *written, unsigned ov);

char written[4];
char digits[12];
char text[80];              // the new text, with a 0 at its end (texts up to 79 characters)

int length(char *s) {
    int n = 0;
    while (s[n] != 0) n++;
    return n;
}

void print(char *s) {
    WriteFile(GetStdHandle(-11), s, (unsigned)length(s), written, 0);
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

// s backwards into text
void reverse(char *s) {
    int k = 0;
    int i = length(s);
    while (i > 0) {
        i--;
        text[k] = s[i];
        k++;
    }
    text[k] = 0;
}

// s in capitals into text
void upper(char *s) {
    int k = 0;
    for (int i = 0; i < length(s); i++) {
        int c = s[i];
        if (c >= 'a' && c <= 'z') c -= 32;
        text[k] = c;
        k++;
    }
    text[k] = 0;
}

int is_vowel(int c) {
    return c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u' || c == 'A' || c == 'E';
}

int main() {
    char *s = "Hello, cBelle!";
    print(s);
    print("\n");
    reverse(s);
    print(text);
    print("\n");
    upper(s);
    print(text);
    print("\n");
    int n = 0;
    for (int i = 0; i < length(s); i++) {
        if (is_vowel(s[i])) n++;
    }
    print_int(length(s));
    print(" characters, ");
    print_int(n);
    print(" vowels\n");
    return 0;
}
