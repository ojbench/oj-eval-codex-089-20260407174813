#include <bits/stdc++.h>
using namespace std;
#include src.hpp
int main(){
    init(64,4); // L=4 -> sizes:4,8,16,32; ram 0..63
    int a = malloc(8);
    cout<<a=<<a<<n; // expect 0
    int b = malloc(4);
    cout<<b=<<b<<n; // expect 8
    int c = malloc(16);
    cout<<c=<<c<<n; // expect 16
    int d = malloc_at(32,32);
    cout<<d=<<d<<n; // expect 32
    int e = malloc(4);
    cout<<e=<<e<<n; // expect -1 (no space)
    free_at(b,4);
    int f = malloc(4);
    cout<<f=<<f<<n; // expect 8
    free_at(a,8);
    free_at(c,16);
    int g = malloc(32);
    cout<<g=<<g<<n; // expect 0
    return 0;
}
