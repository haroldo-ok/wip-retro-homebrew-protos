#include <cstdio>
#include <cstdlib>
#include "../src/logic.h"
int main(int c,char**v){int n=atoi(v[1]);char f[64];sprintf(f,"build/bot%02d.bin",n);FILE*h=fopen(f,"rb");start_level(n);int k;while((k=fgetc(h))!=EOF){tick(k);printf("%d %d %d %d\n",px,pz,py,hd);}}
