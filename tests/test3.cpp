// FUNCTIONS TESTS

//Test calling functions before their definitions
//Should throw error: (use of undeclared identifier 'add')
//int mac() {
//    int x, y;
//    x = y = 5;
//    return add(x, y) + multiply(x, y);
//}


int add(int a, int b) {
    return a + b;
}


int multiply(int a, int b) {
    return a * b;
}

// Corrected version
int mac(int x, int y) {
    return add(x, y) + multiply(x, y);
}

// Recursive function test
int fib(int n) {
    if (n <= 1) return n;
    return fib(n - 1) + fib(n - 2);
}


float unused_function(float& val) {
    return val * 2.0;
}

void abla(int a, float b) {
    a = a + 1;
    b = b + 1.0;
}

int main() {
    int result;
    int fib_result;
    
    result = mac(5, 10);
    // fib_result = fib(6, 6); // Should return 8
    // fib_result = fib(); // Should return 8
    // fib_result = fib(6); // Should return 8
    
    return result;
}