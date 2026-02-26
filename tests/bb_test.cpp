int max(int a, int b) {
    int res;

    if (a > b) {
        res = a;
    } else if (b > a) {
        res = b;
    } else if (a == b) {
        res = a + b;
    }

    return res;

    a = b;
}

int main() {
    return 0;
}