// typedef Base BaseType[10];

int x = 8;

class Base {
    public:
        int x[3];
        int getX();
        int getY();
    private:
        int y;
};

typedef Base BaseType[10];

int Base::getX() {
    return 1;
}

int Base::getY() {
    return y;
}

// typedef Base BaseType[10];

class Derived : /*public*/ Base {
public:
    int z;
    int sum();
    int baseSum(int);
};

// TEST: return different class
// Base foo();

// typedef int malakas;
// Base foo() {
//     malakas d;
//     return d;
// }


// TEST: return same class
// Base foo();

Base boo() {
    Base d;
    return d;
}

int choo();

// TEST: return alias error
// typedef int myarray[5][10];
typedef int myarray;
typedef int myarray2[10];

myarray foo() {
    int a;
    
    return a;
}


int Derived::sum() {
    // return x[0] + y + z;     // inherited fields
    // return x + y + z;     // inherited fields
    return 0;
}

int Derived::baseSum(int x) {
    return getX() + getY();  
}

// int i[] = {0,1,2,3,4,5,6,7};
int j[][2] = {{0,1},{2,3},{4,5},{6,7}};

int main() {
    Base b;
    Derived d;
    int a, c, e;

    // if field access in typedef go backwards.
    BaseType myvar[3];
    Base hey;

    //  Base[3][10] myvar
    // myvar[5][11].x[4] = 5;
    myvar[5][10].x[-1] = 5;

    b.x[0] = 4;
    //b.y = 6;          // private member error

    // d.x[0] = 1;      // inherited
    // d.x = 1;         // inherited
    // d.y = 2;         // inherited
    // d.z = 3;

    a = b.getX();       // 4
    // c = d.sum();        // 1 + 2 + 3 = 6
    //e = d.baseSum();    // 1 + 2 = 3

    return 0;
}