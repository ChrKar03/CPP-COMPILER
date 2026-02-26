// ==========================================
// 1. Constant Folding Test
// ==========================================
// EXPECTED IR:
// - No ADD, SUB, or MUL instructions.
// - Function should just return constant 14.
//   (10 + 20 = 30; 30 / 2 = 15; 15 - 1 = 14)
int test_constant_fold() {
    int a;
    int b;
    int c;
    int d;
    int result;

    a = 10;
    b = 20;
    c = a + b;      // 30
    d = c / 2;      // 15
    result = d - 1; // 14

    return result;
}

// ==========================================
// 2. Algebraic Identities Test
// ==========================================
// EXPECTED IR:
// - No ADD, SUB, MUL, or DIV instructions.
// - Should simply return 'x'.
//   (x + 0 -> x)
//   (x * 1 -> x)
//   (x - 0 -> x)
int test_algebraic(int x) {
    int a;
    int b;
    int c;

    a = x + 0;      // Identity: x
    b = a * 1;      // Identity: x
    c = b - 0;      // Identity: x

    return c;
}

// ==========================================
// 3. Strength Reduction Test
// ==========================================
// EXPECTED IR:
// - MUL instructions should be replaced by SHL (Shift Left).
// - MUL by -1 should be replaced by NEG.
//   (x * 8  -> x << 3)
//   (x * 32 -> x << 5)
//   (x * -1 -> neg x)
int test_strength_reduction(int x) {
    int a;
    int b;
    int c;
    int sum1;
    int sum2;

    a = x * 8;      // Should become: shl x, 3
    b = x * 32;     // Should become: shl x, 5
    c = x * -1;     // Should become: neg x
    
    sum1 = a + b;
    sum2 = sum1 + c;

    return sum2;
}

// ==========================================
// 4. Dead Code Elimination (DCE) Test
// ==========================================
// EXPECTED IR:
// - The calculations for 'a', 'b', and 'c' should be removed completely.
// - Function should only contain "ret 0".
int test_dce(int x) {
    int a;
    int b;
    int c;

    a = x + 10;     // Unused
    b = a * 2;      // Unused (even though it uses a)
    c = 100;        // Unused constant

    return 0;
}

// ==========================================
// 5. Dead Store Elimination (DSE) Test
// ==========================================
// EXPECTED IR:
// - The assignment 'a = 10' should be removed (Dead Store).
// - The assignment 'a = 20' should remain.
// - The assignment 'a = 30' should remain.
int test_dse() {
    int a;
    int val;

    a = 10;         // DEAD: Overwritten by 'a = 20' before any use
    a = 20;         // LIVE: Used by 'val = a' below
    
    val = a;        // This 'use' keeps the previous store alive
    
    a = 30;         // LIVE: New value for 'a', used by return
    
    return a;
}

// ==========================================
// 6. Combined Test (The "Stress Test")
// ==========================================
// Run your optimizer loop until fixed point.
// EXPECTED IR:
// - Should collapse entirely to: return x
int test_combined(int x) {
    int a;
    int b;
    int c;
    int d;
    int unused;

    a = x + 0;      // Algebraic: x
    b = a * 2;      // Strength: x << 1
    c = b * 0;      // Algebraic: 0
    d = c + x;      // Algebraic: 0 + x -> x
    
    unused = x * 5; // DCE: Removed
    
    return d;       // Returns x
}

int main() {
    return 0;
}