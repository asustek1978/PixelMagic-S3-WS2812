#pragma once
// Included after the base drawing primitives and palette in main.cpp.
// All positions are in logical 32x32 coordinates.
static const CRGB ice(75,175,255), navy(7,15,45), cream(255,215,155),
  pink(245,55,120), copper(185,83,27), pine(0,95,37), ink(12,13,28);
void ellipse(int x,int y,int rx,int ry,CRGB c){
  for(int j=-ry;j<=ry;j++)for(int i=-rx;i<=rx;i++)
    if(i*i*ry*ry+j*j*rx*rx<=rx*rx*ry*ry)px(x+i,y+j,c);
}
void ring(int x,int y,int r, int width,CRGB c){
  for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++){
    int d=i*i+j*j;if(d<=r*r&&d>=(r-width)*(r-width))px(x+i,y+j,c);
  }
}
void sky(uint32_t t,int count=24){
  for(int i=0;i<count;i++){uint32_t s=mix(i+319);px(s%32,(s>>10)%23,dim(ice,40+(s+t/50)%95));}
}
void drift(uint32_t t,int count=20){flakes(t,count);}
void reindeer(uint32_t t){
  sky(t);box(0,29,32,3,CRGB(38,72,100));
  // Large face, ears, branching antlers and glowing nose.
  line(9,12,5,4,copper);line(5,6,2,4,copper);line(6,7,9,3,copper);
  line(22,12,26,4,copper);line(26,6,29,4,copper);line(25,7,22,3,copper);
  ellipse(6,15,4,2,brown);ellipse(25,15,4,2,brown);ellipse(6,15,2,1,pink);ellipse(25,15,2,1,pink);
  ellipse(15,20,9,11,copper);ellipse(15,24,7,5,cream);ellipse(15,16,6,6,brown);
  if(t%3900<3650){disk(11,17,1,white);disk(20,17,1,white);px(11,17,ink);px(20,17,ink);}else{line(10,17,12,17,ink);line(19,17,21,17,ink);}
  disk(15,23,3,dim(red,170+uint8_t(85*(1+sinf(t*.005f))/2)));px(14,22,CRGB(255,150,95));line(13,27,17,27,brown);
}
void bell(uint32_t t){
  sky(t);float a=.24f*sinf(t*.003f);float ca=cosf(a),sa=sinf(a);
  auto p=[&](int x,int y,CRGB c){px(15+lroundf(x*ca-y*sa),5+lroundf(x*sa+y*ca),c);};
  for(int y=3;y<=19;y++){int r=y<7?y-1:y<15?6:6+(y-15)/2;for(int x=-r;x<=r;x++)p(x,y,x<-2?CRGB(255,210,65):x>3?copper:gold);}
  for(int x=-10;x<=10;x++){p(x,20,cream);p(x,21,copper);}
  for(int y=22;y<=25;y++)for(int x=-2;x<=2;x++)if(x*x+(y-23)*(y-23)<6)p(x,y,gold);
  box(14,2,3,4,red);ellipse(11,3,4,2,red);ellipse(20,3,4,2,red);
  if((t/350)%2){px(3,14,ice);px(28,14,ice);px(2,17,ice);px(29,17,ice);}
}
void ornament(uint32_t t){
  sky(t);line(15,0,15,5,cream);box(12,5,7,4,gold);
  for(int y=9;y<=30;y++)for(int x=3;x<=28;x++){int dx=x-15,dy=y-19;if(dx*dx+dy*dy<=121){
    int stripe=(x+y+int(t/170))%12;CRGB c=stripe<3?gold:stripe<6?red:CRGB(105,12,55);
    if(dx< -5)c=dim(c,220);if(dx>6)c=dim(c,145);px(x,y,c);}}
  line(8,13,7,18,cream);px(8,12,white);star(22,23,dim(white,150+(t/18)%106));
}
void candy(uint32_t t){
  sky(t);for(int y=4;y<30;y++)for(int x=3;x<29;x++){
    int dx=x-15,dy=y-11;bool hook=y<=12&&dx*dx+dy*dy<=81&&dx*dx+dy*dy>=16;
    bool stem=x>=19&&x<=24&&y>=11&&y<=28;
    if(hook||stem)px(x,y,((x+y+int(t/230))%10<5)?red:cream);
  }
  ellipse(20,19,4,2,green);ellipse(26,19,4,2,green);disk(23,19,2,gold);line(22,20,19,25,green);line(24,20,27,25,green);
  drift(t,12);
}
void stocking(uint32_t t){
  sky(t);box(12,4,14,6,cream);box(13,10,12,15,red);ellipse(15,25,10,5,red);box(5,24,10,5,red);
  ellipse(9,25,4,3,CRGB(180,10,40));box(14,11,2,10,CRGB(255,75,60));
  line(14,15,23,15,cream);line(14,18,23,18,cream);star(19,22,gold);
  for(int i=0;i<5;i++){int y=3+int((t/180+i*5)%9);px(14+i*2,y,dim(gold,160));}
}
void bear(uint32_t t){
  sky(t);ellipse(15,23,11,9,white);disk(6,8,4,white);disk(24,8,4,white);disk(6,8,2,pink);disk(24,8,2,pink);ellipse(15,14,11,10,white);
  ellipse(15,18,6,4,cream);disk(15,16,2,ink);line(15,18,15,20,ink);line(12,20,18,20,ink);
  if(t%3700<3450){px(10,12,ink);px(20,12,ink);}else{line(9,12,11,12,ink);line(19,12,21,12,ink);}
  box(7,23,17,3,blue);box(20,25,4,6,ice);disk(5,25,3,cream);disk(26,25,3,cream);drift(t,11);
}
void wreath(uint32_t t){
  sky(t);ring(15,16,13,5,pine);ring(15,16,12,3,green);
  for(int i=0;i<22;i++){float a=i*6.2831853f/22;int x=15+lroundf(10*cosf(a)),y=16+lroundf(10*sinf(a));disk(x,y,1,((i+t/450)%5==0)?gold:((i%3==0)?red:darkgreen));}
  ellipse(11,25,5,3,red);ellipse(20,25,5,3,red);disk(15,25,2,gold);line(14,26,10,31,red);line(16,26,20,31,red);
}
void lantern(uint32_t t){
  sky(t);ring(15,4,3,1,copper);box(9,7,13,2,copper);box(7,9,17,2,gold);box(8,11,15,16,CRGB(70,30,18));
  for(int y=12;y<26;y++)for(int x=10;x<22;x++){int d=abs(x-15)+abs(y-19);px(x,y,dim(CRGB(255,130,16),max(25,200-d*13+int(mix(t/180)%25))));}
  box(14,20,4,5,cream);disk(16,18,2,gold);px(16+int((t/220)%2),16,cream);
  line(15,11,15,26,copper);line(8,19,22,19,copper);box(6,27,19,3,gold);drift(t,15);
}
void train(uint32_t t){
  sky(t);box(0,26,32,6,CRGB(40,68,92));line(0,29,31,29,copper);
  int x=int((t/85)%68)-35;
  for(int k=0;k<2;k++){int a=x+k*11;box(a,19,10,7,red);box(a+1,17,8,2,cream);box(a+2,20,3,3,gold);box(a+6,20,3,3,gold);disk(a+2,27,2,ink);disk(a+7,27,2,ink);px(a+2,27,copper);px(a+7,27,copper);}
  int a=x+22;box(a,16,7,10,green);box(a-1,15,9,2,cream);box(a+7,20,7,6,red);box(a+10,15,2,5,brown);box(a+2,18,3,4,gold);disk(a+2,27,2,ink);disk(a+10,27,2,ink);px(a+13,21,white);
  for(int i=0;i<4;i++){int h=(t/160+i*3)%11;px(a+10-h/2,14-h,dim(snow,150-h*10));}drift(t,12);
}
void sleigh(uint32_t t){
  sky(t);disk(22,8,7,cream);disk(25,6,6,CRGB::Black);box(0,30,32,2,CRGB(32,57,90));
  int x=int((t/115)%65)-33,y=17+lroundf(2*sinf(t*.002f));
  // Sleigh follows a small reindeer silhouette.
  box(x,y,10,5,red);ellipse(x+3,y+1,4,3,red);disk(x+5,y-3,2,cream);tri(x+5,y-8,4,red);box(x+1,y-2,3,3,gold);
  line(x-1,y+7,x+12,y+7,gold);line(x+12,y+7,x+13,y+5,gold);line(x+3,y+5,x+3,y+7,gold);line(x+8,y+5,x+8,y+7,gold);
  line(x+10,y+1,x+20,y-2,copper);ellipse(x+23,y-1,5,3,copper);box(x+26,y-6,2,6,copper);disk(x+28,y-6,2,copper);px(x+30,y-6,red);
  line(x+27,y-7,x+25,y-10,copper);line(x+27,y-8,x+29,y-11,copper);
  int k=(t/150)%2;line(x+20,y+1,x+17+k*4,y+5,copper);line(x+26,y+1,x+29-k*4,y+5,copper);drift(t,10);
}
void owl(uint32_t t){
  sky(t);disk(25,5,3,cream);line(0,29,31,29,brown);line(5,29,1,25,brown);ellipse(15,20,10,10,copper);ellipse(15,21,6,7,cream);
  tri(8,4,6,brown);tri(22,4,6,brown);ellipse(15,12,10,7,brown);disk(10,12,5,cream);disk(20,12,5,cream);
  if(t%4500<4230){disk(10,12,2,ink);disk(20,12,2,ink);px(9,11,white);px(19,11,white);}else{line(8,12,12,12,ink);line(18,12,22,12,ink);}
  tri(15,14,3,gold);box(7,18,17,2,red);box(21,19,2,5,red);box(10,28,3,2,gold);box(18,28,3,2,gold);drift(t,14);
}
void aurora(uint32_t t){
  sky(t,36);for(int x=0;x<32;x++){float y=7+4*sinf(x*.20f+t*.0007f)+3*sinf(x*.37f-t*.0009f);
    for(int j=0;j<13;j++){int b=160-j*11;CRGB c=CHSV(96+j*5+int(10*sinf(x*.3f+t*.001f)),220,b);px(x,lroundf(y)+j,c);}}
  for(int x=0;x<32;x++){int h=4+mix(x/4+19)%5;box(x,32-h,1,h,navy);}tri(5,19,13,pine);tri(26,17,15,darkgreen);star(25,4,cream);
}
void forest(uint32_t t){
  sky(t);disk(23,6,5,CRGB(115,155,205));for(int x=0;x<32;x++){int h=4+lroundf(2*sinf(x*.25f));box(x,32-h,1,h,CRGB(45,76,108));}
  for(int i=0;i<5;i++){int x=2+i*7,y=10+int(mix(i)%8);tri(x,y,28-y,darkgreen);tri(x,y,12,pine);for(int j=0;j<4;j++){int yy=y+3+j*3;px(x-j,yy,snow);px(x+j,yy,snow);}}
  drift(t,42);
}
void frost(uint32_t t){
  uint32_t p=t%8000;int reach=p<5000?int(p*24/5000):24;const CRGB shades[]={ice,snow,CRGB(35,90,185)};
  for(int k=0;k<12;k++){float a=k*6.2831853f/12;int sx=15+lroundf(21*cosf(a)),sy=15+lroundf(21*sinf(a));
    int ex=sx-lroundf(reach*cosf(a)),ey=sy-lroundf(reach*sinf(a));line(sx,sy,ex,ey,shades[k%3]);
    for(int r=4;r<reach;r+=5){int x=sx-lroundf(r*cosf(a)),y=sy-lroundf(r*sinf(a));float b=a+1.1f;line(x,y,x+lroundf(4*cosf(b)),y+lroundf(4*sinf(b)),snow);b=a-1.1f;line(x,y,x+lroundf(4*cosf(b)),y+lroundf(4*sinf(b)),ice);}}
  if(p>5000)star(15,15,white);
}
void snowglobe(uint32_t t){
  sky(t,12);ring(15,14,13,1,ice);ring(15,14,12,1,CRGB(28,75,130));
  for(int y=3;y<26;y++)for(int x=4;x<28;x++)if((x-15)*(x-15)+(y-14)*(y-14)<121&&y>20)px(x,y,CRGB(50,90,140));
  box(14,20,3,3,brown);tri(15,7,13,green);star(15,6,gold);px(13,14,red);px(17,17,gold);px(15,18,blue);
  for(int i=0;i<24;i++){uint32_t s=mix(i+741);int x=4+s%24,y=3+((s>>12)+t/(120+s%100))%23;if((x-15)*(x-15)+(y-14)*(y-14)<115)px(x,y,dim(white,150+s%105));}
  box(7,26,18,5,copper);box(5,29,22,2,gold);line(6,9,8,6,white);
}
void fireplace(uint32_t t){
  box(2,4,28,27,CRGB(80,34,22));box(6,9,20,19,ink);box(0,3,32,3,copper);box(1,29,30,3,copper);
  for(int y=7;y<28;y+=4){line(2,y,5,y,brown);line(26,y,29,y,brown);}box(10,25,13,2,brown);line(9,27,21,24,copper);
  for(int x=8;x<24;x++){int h=5+int(mix(x*71+t/145)%10);for(int j=0;j<h;j++){uint8_t heat=uint8_t(255-j*190/h);px(x,24-j,HeatColor(heat));}}
  for(int i=0;i<7;i++){uint32_t s=mix(i+17);int y=24-(t/110+s%19)%19;px(9+s%14,y,dim(gold,100));}
  for(int i=0;i<3;i++){int x=4+i*10;box(x,0,3,3,green);px(x+1,1,red);}
}
void clockScene(uint32_t t){
  sky(t);ring(15,15,13,2,gold);ring(15,15,10,1,CRGB(55,33,18));
  for(int i=0;i<12;i++){float a=i*6.2831853f/12;int x=15+lroundf(11*sinf(a)),y=15-lroundf(11*cosf(a));disk(x,y,i%3==0?1:0,cream);}
  // Decorative clock, not a real-time clock: hands advance in an animated loop.
  float a=-.8f+.8f*float(t%6000)/6000;line(15,15,15+lroundf(8*sinf(a)),15-lroundf(8*cosf(a)),white);line(15,15,14,9,cream);disk(15,15,1,red);
  if(t%6000>5100){star(4,3,ice);star(27,27,ice);}
}
