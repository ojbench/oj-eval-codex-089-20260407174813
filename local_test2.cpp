#include src.hpp
#include <iostream>
using namespace std;
int main(){
    init(64,4);
    int a = malloc(8);
    cout << a= << a << n;
    int b = malloc(4);
    cout << b= << b << n;
    int c = malloc(16);
    cout << c= << c << n;
    int d = malloc_at(32,32);
    cout << d= << d << n;
    int e = malloc(4);
    cout << e= << e << n;
    free_at(b,4);
    int f = malloc(4);
    cout << f= << f << n;
    free_at(a,8);
    free_at(c,16);
    int g = malloc(32);
    cout << g= << g << n;
    return 0;
}
