// EXPRESSIONS TESTS

int main() {
    int i, j;
    i = j = 1;

    // BINARY EXPRESSION TESTS
    i = j + 1;
    i = j - 1;
    i = j * 2;
    i = j / 2;
    i = j % 2;

    //UNARY EXPRESSION TESTS
    i = -i;
    i = !i;
    i++;
    i--;
    --i;
    ++i;
    i = i++;
    i = ++i;
    i = i--;
    i = --i;
    
    i = sizeof(i);

    i = j/0;
    i = ++i;
    i = ++i;
    i = i--;
    i = --i;

    return i;
}