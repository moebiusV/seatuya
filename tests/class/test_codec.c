#include "config.h"  /* first: the feature-test macros configure chose */
#include "seatuya_codec.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
extern const tuya_cat_device_t tuya_cat_dev_inkbird_sousvide_cooker;
static int ran,f;
static void ck(const char*n,int c){ran++;if(!c){f++;printf("  FAIL %s\n",n);}else printf("  ok   %s\n",n);}

static const char guard_strs[] =
    "\0"           /* 0 */
    "mode\0"       /* 1 */
    "unit\0"       /* 6 */
    "auto\0"       /* 11 */
    "celsius\0"    /* 16 */
    "fahrenheit\0" /* 24 */
    "F";           /* 35 */

static const tuya_cat_dp_t guard_dps[] = {
    { .id = 1, .type = TUYA_DPT_STRING, .name = 1, .map_first = 1, .map_count = 3 },
    { .id = 2, .type = TUYA_DPT_STRING, .name = 6, .map_first = 0, .map_count = 1 },
};

static const tuya_cat_map_t guard_maps[] = {
    /* index 0: unrelated map so dp 1 starts at map_first = 1 */
    { .dps_val = 35, .value = 35, .parent = 0xffff },
    /* index 1: parent mapping for dp 1, constrained by "unit" (dp 2) */
    { .dps_val = 11, .value = 16, .parent = 0xffff, .constraint = 6 },
    /* index 2: condition child overriding when unit == "F" */
    { .dps_val = 35, .value = 24, .parent = 1, .flags = TUYA_MAPF_CONDITION },
    /* index 3: default condition child */
    { .value = 16, .parent = 1, .flags = TUYA_MAPF_CONDITION | TUYA_MAPF_DEFAULT },
};

static const tuya_cat_device_t guard_dev = {
    .config = "guard_test",
    .strings = guard_strs,
    .name = "guard_test",
    .dps = guard_dps,
    .maps = guard_maps,
    .n_dps = 2,
    .n_maps = 4,
};

static const char *guard_get(void *ctx, uint16_t dp_id)
{
    return dp_id == 2 ? (const char *)ctx : NULL;
}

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

    printf("\nguard evaluation: constrained mapping with non-zero map_first\n");
    {
        tuya_guard_state_t st_f = { guard_get, "F" };
        tuya_guard_state_t st_c = { guard_get, "C" };
        ck("null state -> parent celsius", tuya_codec_decode(&guard_dev,1,"auto",NULL,&v)==0 && v.t==TUYA_V_STR && !strcmp(v.u.s,"celsius"));
        ck("unit=F -> child fahrenheit", tuya_codec_decode(&guard_dev,1,"auto",&st_f,&v)==0 && v.t==TUYA_V_STR && !strcmp(v.u.s,"fahrenheit"));
        ck("unit=C -> default celsius", tuya_codec_decode(&guard_dev,1,"auto",&st_c,&v)==0 && v.t==TUYA_V_STR && !strcmp(v.u.s,"celsius"));
    }

    printf("\n%d checks, %d failures\n",ran,f);
    return f!=0;
}
