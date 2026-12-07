#include "config.h"  /* first: the feature-test macros configure chose */
#include "seatuya_codec.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
extern const tuya_cat_device_t tuya_cat_dev_inkbird_sousvide_cooker;
static int ran,f;
static void ck(const char*n,int c){ran++;if(!c){f++;printf("  FAIL %s\n",n);}else printf("  ok   %s\n",n);}
int main(void){
    const tuya_cat_device_t *d=&tuya_cat_dev_inkbird_sousvide_cooker;
    tuya_wire_t w; tuya_value_t v;

    printf("ENCODE (human -> wire): the transducer forward\n");
    ck("55.0 -> temp dp103 scaled", tuya_codec_encode(d,103,tuya_v_float(55.0),&w)==0 && w.k==TUYA_W_INT && w.i==550);
    ck("200.0 -> clamped to 960",   tuya_codec_encode(d,103,tuya_v_float(200.0),&w)==0 && w.i==960);
    ck("'heat' -> hvac_mode bool true", tuya_codec_encode(d,101,tuya_v_str("heat"),&w)==0 && w.k==TUYA_W_BOOL && w.b==1);
    ck("'off' -> hvac_mode bool false",  tuya_codec_encode(d,101,tuya_v_str("off"),&w)==0 && w.k==TUYA_W_BOOL && w.b==0);

    printf("\nDECODE (wire -> human): the transducer reverse\n");
    ck("'550' -> 55.0 (unscaled)", tuya_codec_decode(d,103,"550",NULL,&v)==0 && v.t==TUYA_V_FLOAT && fabs(v.u.f-55.0)<1e-9);
    ck("'true' -> 'heat'", tuya_codec_decode(d,101,"true",NULL,&v)==0 && v.t==TUYA_V_STR && !strcmp(v.u.s,"heat"));
    ck("'false' -> 'off'", tuya_codec_decode(d,101,"false",NULL,&v)==0 && v.t==TUYA_V_STR && !strcmp(v.u.s,"off"));

    printf("\nround-trip: encode then decode returns the original label\n");
    tuya_codec_encode(d,101,tuya_v_str("heat"),&w);
    tuya_codec_decode(d,101,w.b?"true":"false",NULL,&v);
    ck("heat -> wire -> heat", v.t==TUYA_V_STR && !strcmp(v.u.s,"heat"));

    printf("\n%d checks, %d failures\n",ran,f);
    return f!=0;
}
