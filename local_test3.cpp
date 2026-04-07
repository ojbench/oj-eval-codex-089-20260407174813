#include src.hpp
#include <iostream>
int main(){
    init(64,4);
    int a = malloc(8);
    std::cout << a= << a << n;
    int b = malloc(4);
    std::cout << b= << b << n;
    int c = malloc(16);
    std::cout << c= << c << n;
    int d = malloc_at(32,32);
    std::cout << d= << d << n;
    int e = malloc(4);
    std::cout << e= << e << n;
    free_at(b,4);
    int f = malloc(4);
    std::cout << f= << f << n;
    free_at(a,8);
    free_at(c,16);
    int g = malloc(32);
    std::cout << g= << g << n;
    return 0;
}
