#ifndef BT4_RADIAL36_H
#define BT4_RADIAL36_H
/* Native pad axes: negative Y is up. Opening never selects. Neutral <= .25,
 * deliberate cardinal selection >= .65; equal diagonals choose vertical. */
static int B36_Neutral(float x,float y){return x>=-.25f&&x<=.25f&&y>=-.25f&&y<=.25f;}
static int B36_Direction(float x,float y){
 float ax=x<0?-x:x,ay=y<0?-y:y;
 if(ax<.65f&&ay<.65f)return -1;
 if(ax>ay)return x<0?0:2;
 return y<0?1:3;
}
static int B36_Select(int*armed,float x,float y){
 if(B36_Neutral(x,y)){*armed=1;return -1;}
 if(!*armed)return -1;
 int d=B36_Direction(x,y);if(d>=0)*armed=0;return d;
}
#endif
