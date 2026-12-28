// packs the encoder's symbols into bits: gen/sym.bin -> gen/stream.bin + gen/huff.bin.  codes are at most 10 bits.
// tables: colour set, slot step, high byte of the three kinds of mask number, then five for the cell codes, chosen by the code before
// (start, skip, plain colour, repeat, new tile / tile in memory).  each table: 1024 symbols, then 1024 lengths
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <algorithm>
#include <cstring>
using namespace std;typedef unsigned char u8;typedef unsigned U;
#define NT 11
static long cnt[NT][256];static int len_[NT][256];static U code[NT][256];
static void lengths(int t){ // package-merge, limit 10
  vector<pair<long,vector<int>>> base;for(int i=0;i<256;i++)if(cnt[t][i])base.push_back({cnt[t][i],{i}});sort(base.begin(),base.end());if(base.size()<2){for(int i=0;i<256&&base.size()<2;i++)if(!cnt[t][i])base.push_back({0,{i}});}
  vector<pair<long,vector<int>>> prev;for(int l=0;l<10;l++){vector<pair<long,vector<int>>> m;for(size_t i=0;i+1<prev.size();i+=2){auto v=prev[i].second;v.insert(v.end(),prev[i+1].second.begin(),prev[i+1].second.end());m.push_back({prev[i].first+prev[i+1].first,v});}
    m.insert(m.end(),base.begin(),base.end());sort(m.begin(),m.end(),[](auto&a,auto&b){return a.first<b.first;});prev=m;}
  for(size_t i=0;i<2*base.size()-2;i++)for(int s:prev[i].second)len_[t][s]++;U c=0;for(int l=1;l<=10;l++){for(int i=0;i<256;i++)if(len_[t][i]==l)code[t][i]=c++;c<<=1;}}
int main(){vector<int> sym;FILE*f=fopen("gen/sym.bin","rb");int v;while(fread(&v,4,1,f)==1)sym.push_back(v);fclose(f);
  vector<int> tab(sym.size());int cl=0;for(size_t i=0;i<sym.size();i++){int c=sym[i]>>16,w=sym[i]&65535;int t=-1;if(c<2)t=c;else if(c<5)t=c,w>>=8;else if(c==6){t=5+cl;cl=!w?0:w<0x40?1:w<0x60?2:w<0x80?3:w<0xC0?4:5;}tab[i]=t;if(t>=0)cnt[t][w]++;}
  for(int t=0;t<NT;t++)lengths(t);
  vector<long> starts;int M[8];FILE*q=fopen("gen/clips.txt","r");int a[4];vector<vector<long>> cp;while(fscanf(q,"%d %d %d %d",a,a+1,a+2,a+3)==4){cp.push_back({a[0],a[1],a[2],a[3]});for(int k=1;k<4;k++)starts.push_back(a[k]);}fclose(q);sort(starts.begin(),starts.end());
  vector<u8> out;unsigned long long acc=0;int nb=0;auto put=[&](U c,int l){acc=acc<<l|c;nb+=l;while(nb>=8){out.push_back(acc>>(nb-8)&255);nb-=8;}};auto align=[&]{if(nb)put(0,8-nb);if(out.size()&1)out.push_back(0);};
  vector<long> at(sym.size()+1);size_t si=0;for(size_t i=0;i<sym.size();i++){while(si<starts.size()&&starts[si]==(long)i){align();at[i]=out.size();si++;}int c=sym[i]>>16,w=sym[i]&65535,t=tab[i];
    if(c==9)put(w,16);else if(c>=7)put(w,8);else if(c>=2&&c<=4){put(code[t][w>>8],len_[t][w>>8]);put(w&255,8);}else put(code[t][w],len_[t][w]);}
  align();at[sym.size()]=out.size();for(int i=0;i<8;i++)out.push_back(0);f=fopen("gen/stream.bin","wb");fwrite(out.data(),1,out.size(),f);fclose(f);
  f=fopen("gen/clipb.txt","w");for(auto&c:cp)fprintf(f,"%ld %ld %ld %ld\n",c[0],at[c[1]],at[c[2]],at[c[3]]);fclose(f);
  f=fopen("gen/huff.bin","wb");for(int t=0;t<NT;t++){u8 s[1024]={0},l[1024];memset(l,1,1024);for(int i=0;i<256;i++)if(len_[t][i]){int k=len_[t][i];for(int j=0;j<1<<(10-k);j++){int x=code[t][i]<<(10-k)|j;s[x]=i;l[x]=k;}}fwrite(s,1,1024,f);fwrite(l,1,1024,f);}fclose(f);
  printf("bit stream %zu KB\n",out.size()/1024);}
