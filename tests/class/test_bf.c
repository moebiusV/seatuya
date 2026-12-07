#include "config.h"  /* first: the feature-test macros configure chose */
#include "seatuya_class.h"
#include <stdio.h>
#include <string.h>
extern const tuya_cat_device_t tuya_cat_dev_abir_x8_vacuum;
static int ran,f;
static void ck(const char*n,int c){ran++;if(!c){f++;printf("  FAIL %s\n",n);}else printf("  ok   %s\n",n);}
int main(void){
    const tuya_cat_device_t *d=&tuya_cat_dev_abir_x8_vacuum;
    const char *R="description";  /* the named fault bitfield on dp28 */
    printf("decode a value into active fault names (by role name)\n");
    const char *names[16]; int n;
    n=tuya_bitfield_decode(d,R,10,names,16);   /* 10 = 8|2 */
    ck("value 10 -> 2 active faults", n==2);
    int lwh=0,rwh=0; for(int i=0;i<n;i++){if(!strcmp(names[i],"left_wheel_hanging"))lwh=1;if(!strcmp(names[i],"right_wheel_hanging"))rwh=1;}
    ck("  left_wheel_hanging active", lwh);
    ck("  right_wheel_hanging active", rwh);
    printf("\ntest a bit by MEANING (not position)\n");
    ck("'left_wheel_hanging' set in 10", tuya_bitfield_test(d,R,10,"left_wheel_hanging")==1);
    ck("'main_brush_stuck' clear in 10", tuya_bitfield_test(d,R,10,"main_brush_stuck")==0);
    ck("unknown name -> -1", tuya_bitfield_test(d,R,10,"nope")==-1);
    printf("\nname <-> bit location\n");
    ck("mask('main_brush_stuck')==4", tuya_bitfield_mask(d,R,"main_brush_stuck")==4);
    ck("mask('cliff')==64", tuya_bitfield_mask(d,R,"cliff")==64);
    ck("bit pos 2 -> main_brush_stuck", tuya_bitfield_name_at(d,R,2)&&!strcmp(tuya_bitfield_name_at(d,R,2),"main_brush_stuck"));
    ck("bit pos 6 -> cliff", tuya_bitfield_name_at(d,R,6)&&!strcmp(tuya_bitfield_name_at(d,R,6),"cliff"));
    printf("\nset/clear a bit by name -> new value\n");
    ck("set 'cliff' on 0 -> 64", tuya_bitfield_set(d,R,0,"cliff",1)==64);
    ck("clear 'left_wheel_hanging' from 10 -> 8", tuya_bitfield_set(d,R,10,"left_wheel_hanging",0)==8);
    printf("\nby bit position (pure)\n");
    ck("bit 3 of 10 set", tuya_bit_get(10,3)==1);
    ck("set bit 6 on 0 -> 64", tuya_bit_set(0,6,1)==64);
    printf("\n%d checks, %d failures\n",ran,f);
    return f!=0;
}
