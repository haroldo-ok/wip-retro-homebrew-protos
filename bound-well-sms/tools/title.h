static const char*FONT_T[8]={ // B O U N D W E L  as 5x7 rows, hand drawn
"11110100011000111110100011000111110","01110100011000110001100011000101110","10001100011000110001100011000101110","10001110011010110101101011001110001",
"11110100011000110001100011000111110","10001100011000110101101011101110001","11111100001000011110100001000011111","10000100001000010000100001000011111"};
void title(View&v){
 setcam(0,20,0,92);cam.x=-34;clearfb();gHZ=88;
 // backdrop room (own geometry 0)
 room(G[2],false,false);
 // knock back depth so the letters always sit in front
 for(auto&r:zb)for(float&z:r)z*=0.02f;
 int word[9]={0,1,2,3,4,5,6,7,7};
 for(int row=0;row<2;row++){int a=row?5:0,b=row?9:5;float s=row?5.6f:5.6f;float tw=(b-a)*6*s-s;
  for(int i=a;i<b;i++)for(int y=0;y<7;y++)for(int x=0;x<5;){const char*f=FONT_T[word[i]];if(f[y*5+x]!='1'){x++;continue;}int n=1;while(x+n<5&&f[y*5+x+n]=='1')n++;
   float ox=cam.x-tw/2+(i-a)*6*s,oy=(row?88:139)-y*s,oz=cam.z+118;
   box(ox+x*s,ox+(x+n)*s,oy-s,oy,oz,oz+13,13,14,9+(i&3),0);x+=n;}}
 gHZ=HZ;v.cap=250;grab(v);v.pre={0,0,0};
}
