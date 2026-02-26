////////////////////////////////////////////////////
//// VARIABLE DECLARATIONS and ASSIGNMENTS TEST ////
////////////////////////////////////////////////////

//  --- Valid declarations ---  //

int z;
typedef int hello[5];
typedef hello world[10];
char str[7] = "xristo";

const float pi = 3.14;

int main() {
   char a[4]; 
   int n ;
   world hvar[7];          // creates int[7][10][5]

//  --- Invalid declarations ---  // 

//void k;                  // variable cannot be of type void.     


//  --- Valid assignments ---  //

   z = n = 20;             // chained assignment & assingment to global
   a = "hey";              // array initialization from string
   hvar[0][0][0] = 10;     // assignment to 3D array element

//  --- Invalid assignments ---  //

   // pi = 3.1415;          // cannot assign to const
   // hvar[0] = 0;
   // a[4] = 'a';           // out of bounds
   // n = 'a';              // incopatible types (n is int)
   // hvar = 3.14;          // cannot assign array (maybe should check typename mismatch first?)
   // hvar[0]['a'] = 40;    // invalid index type
   // hvar[0] = 50;         // cannot assign to array (missing 1 index)
   // hvar[0][0][0][0] = 60;   // too many indices
}