#ifndef BT4_HP35_H
#define BT4_HP35_H
#include <stdint.h>
#define H35_WORDS 52
#define H35_VERSION 0x48333501u
static int H35_Valid(const uint32_t *v){
 int i;if(v[0]!=H35_VERSION||v[1]>2)return 0;
 for(i=0;i<10;i++){const uint32_t*r=v+2+i*5;
  if(r[0]<1||r[0]>100||r[1]>9999999||r[2]>9999999||r[3]<1||r[3]>100||r[4]>1)return 0;}
 return 1;
}
#endif
