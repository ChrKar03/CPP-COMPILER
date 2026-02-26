// TODO: fix assignment rule to check recursively when finding type->t_kind = TYPE_id


// GLOBAL VARIABLE DECL TEST
//int z;

// // FULL PARAM FUNC DECL TEST
//int foo(int x) {
//    x = 5;
//    return x+1;
//}

// CLASS DECL TEST

typedef int access;
typedef access helloworld;

class hello {
    public:
        int memberVar;
        int memberFunc(int);
        int memberFunc(char);
        // duplicate function test //
        //int memberFunc(helloworld); 
        //int memberFunc(char);
        int memberFunc(int&);
};

//int hello::memberFunc(int x) {
//    return x * 2;
//}
//
//int hello::memberFunc(char x) {
//    return x;
//}

////definition of non declared method test //
//int hello::memberFunc(float x) {
//    return x + 10;
//}


//////////////////////
// inheritance test // (continues on main)
//////////////////////
class world:hello {
    public:
        int worldFunc(int);
};


int customfunc(int a[20], char b) {
    return 5;
}

int main() {
    // inheritance test continuation //
    world wobj;
    
    // VARIABLE DECLARATIONS TEST
    char a[4]; 
    int n, i;
    int j; 
    //ASSIGNMENT TESTS
    //z = 2;
    //j = 0;
    //a = "hey";
    //n = 2;

    //int test[30];
    //n = customfunc(test, 'a');

    wobj.memberVar = 10; // from hello
    
    wobj.memberFunc('a');

    // BINARY EXPRESSION TESTS
    
    // n = i + 1;
    // n = i - 1;
    // n = i * 2;
    // n = i / 2;
    // n = i % 2;
    
    // UNARY EXPRESSION TESTS
    // n = -n;
    // n = !n;
    // n++;
    // n--;
    // --n;
    // ++n;
    // n = n++;
    // n = ++n;
    // n = n--;
    // n = --n;
    // n = sizeof(n);
    
    // Valid Boundary Tests
    //a[3] = 'd';
    // Invalid Boundary Tests
    //a[4] = 'd'; 

    // STATEMENTS TESTS
    
    //if(n > 0) {
    //   int i;
    //} 
    //else {
    //    ;
    //}

    
    //while(n) {
    //    int i;
    //}

    
    //for(i = 0; i < 5; i = i + 1) {
    //    int i;
    //}

    // FUNCTION CALL TEST
    //n = foo(n);
    //foo(10);
    //foo(a);

    // INPUT/OUTPUT TESTS
    //cout << "tsifsa";
    //cin >> n;

    return 0;
}
