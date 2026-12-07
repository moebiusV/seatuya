#include "config.h"  /* first: the feature-test macros configure chose */
#include "seatuya_catalog.h"
#include <stdio.h>
#include <string.h>
extern const tuya_cat_device_t tuya_cat_dev_inkbird_sousvide_cooker;
extern const tuya_cat_device_t tuya_cat_dev_arlec_pb88uha_s2_switch;
extern const tuya_cat_device_t tuya_cat_dev_airton_aircon;

static int streq(const char *a, const char *b){ return a && b && strcmp(a,b)==0; }

/* the entity whose tuya-local key is KEY, or NULL */
static const tuya_cat_ent_t *ent_by_key(const tuya_cat_device_t *d, const char *key){
    for (int i=0;i<d->n_ents;i++) if (streq(tuya_cat_str(d,d->ents[i].key),key)) return &d->ents[i];
    return NULL;
}
static int ran=0,f=0;
static void ck(const char*n,int c){ran++;if(!c){f++;printf("  FAIL %s\n",n);}else printf("  ok   %s\n",n);}
static void ci(const char*n,long g,long w){ran++;if(g!=w){f++;printf("  FAIL %-44s got %ld want %ld\n",n,g,w);}else printf("  ok   %-44s %ld\n",n,g);}
int main(void){
    const tuya_cat_device_t *d = &tuya_cat_dev_inkbird_sousvide_cooker;
    int32_t lo=0,hi=0,raw=0;

    printf("device\n");
    ck("config stem", !strcmp(d->config,"inkbird_sousvide_cooker"));
    ck("name", !strcmp(d->name,"Sous vide"));
    ci("entities", d->n_ents, 7);
    ci("data points", d->n_dps, 12);
    ck("product id present", d->products[0] != 0);
    ck("product id", !strcmp(tuya_cat_str(d,d->products[0]),"ljrmmds82n6kln4u"));

    printf("\nlookup by name\n");
    ci("temperature -> dp 103", tuya_cat_dp_by_name(d,"temperature"), 103);
    ci("hvac_mode -> dp 101", tuya_cat_dp_by_name(d,"hvac_mode"), 101);
    ci("fault -> dp 107", tuya_cat_dp_by_name(d,"fault"), 107);
    ci("unknown name -> 0", tuya_cat_dp_by_name(d,"no_such_dp"), 0);

    printf("\nthe thing a bare dp table cannot do: scale\n");
    ci("dp 103 scale", tuya_cat_dp_scale(d,103), 10);
    ck("dp 103 unit", !strcmp(tuya_cat_dp_unit(d,103),"C"));
    ci("raw 550 really means 55.0 C", 550/tuya_cat_dp_scale(d,103), 55);
    ci("dp 104 current_temperature also scaled", tuya_cat_dp_scale(d,104), 10);
    ci("unscaled dp returns 1, not 0", tuya_cat_dp_scale(d,105), 1);

    printf("\nrange\n");
    ci("dp 103 has range", tuya_cat_dp_range(d,103,&lo,&hi), 0);
    ci("  min", lo, 0); ci("  max", hi, 960);
    ci("  i.e. 0.0 to 96.0 C", hi/tuya_cat_dp_scale(d,103), 96);
    ci("dp 105 cooking time range", tuya_cat_dp_range(d,105,&lo,&hi), 0);
    ci("  max minutes", hi, 5999);
    ci("dp 104 declares none", tuya_cat_dp_range(d,104,&lo,&hi), -1);

    printf("\nenum translation, both directions\n");
    ck("dp 101 raw 1 -> heat",
       tuya_cat_map_to_value(d,101,1) && !strcmp(tuya_cat_map_to_value(d,101,1),"heat"));
    ck("dp 101 raw 0 -> off (false, not null)",
       tuya_cat_map_to_value(d,101,0) && !strcmp(tuya_cat_map_to_value(d,101,0),"off"));
    ci("heat -> raw", tuya_cat_map_from_value(d,101,"heat",&raw), 0);
    ci("  value", raw, 1);
    ci("off -> raw", tuya_cat_map_from_value(d,101,"off",&raw), 0);
    ci("  value", raw, 0);
    ci("unknown label rejected", tuya_cat_map_from_value(d,101,"boil",&raw), -1);

    printf("\ntypes and flags\n");
    ci("dp 103 is integer", tuya_cat_dp_type(d,103), TUYA_DPT_INTEGER);
    ci("dp 101 is boolean", tuya_cat_dp_type(d,101), TUYA_DPT_BOOLEAN);
    ci("dp 107 fault is hidden",
       (tuya_cat_dp_flags(d,107) & TUYA_DPF_HIDDEN) != 0, 1);
    ci("dp 102 hvac_action is optional",
       (tuya_cat_dp_flags(d,102) & TUYA_DPF_OPTIONAL) != 0, 1);
    ci("dp 103 flags say it has a range",
       (tuya_cat_dp_flags(d,103) & TUYA_DPF_HAS_RANGE) != 0, 1);

    printf("\nmissing dp is not a crash\n");
    ci("type", tuya_cat_dp_type(d,999), -1);
    ck("unit", tuya_cat_dp_unit(d,999) == NULL);
    ci("scale defaults to 1", tuya_cat_dp_scale(d,999), 1);
    ck("map", tuya_cat_map_to_value(d,999,0) == NULL);
    ci("index", tuya_cat_dp_index(d,999), -1);

    printf("\nentity keys, as tuya-local makes them (helpers/device_config.py config_id)\n");
    ck("climate with no name, key or class -> climate", ent_by_key(d,"climate") != NULL);
    ck("named \"Cooking time\" -> number_cooking_time", ent_by_key(d,"number_cooking_time") != NULL);
    ck("translation_key -> sensor_time_remaining", ent_by_key(d,"sensor_time_remaining") != NULL);
    ck("class only -> binary_sensor_problem", ent_by_key(d,"binary_sensor_problem") != NULL);
    {
        const tuya_cat_device_t *s = &tuya_cat_dev_arlec_pb88uha_s2_switch;
        const tuya_cat_ent_t *o2 = ent_by_key(s,"switch_outlet_2");
        ck("placeholder x=2 in outlet_x -> switch_outlet_2", o2 != NULL);
        ck("  its translation_key is outlet_x", o2 && streq(tuya_cat_str(s,o2->tkey),"outlet_x"));
        ck("  its placeholders are x=2", o2 && streq(tuya_cat_str(s,o2->placeholders),"x=2"));
        ck("timer 4 -> time_timer_4", ent_by_key(s,"time_timer_4") != NULL);
        ci("every key unique (10 entities)", s->n_ents, 10);
        ck("product manufacturer", s->n_prods==1 && streq(tuya_cat_str(s,s->prodinfo[0].manufacturer),"Arlec"));
    }

    printf("\na dps_val that is a list matches any of its values\n");
    {
        const tuya_cat_device_t *a = &tuya_cat_dev_airton_aircon;
        const tuya_cat_map_t *m = NULL;
        for (int i=0;i<a->n_maps;i++) if (a->maps[i].flags & TUYA_MAPF_DPSVAL_LIST) { m=&a->maps[i]; break; }
        ck("airton_aircon has one ([auto, heat, wet, fan])", m && m->list_count==4);
        ck("  matches heat", m && tuya_cat_map_matches(a,m,0,0,"heat"));
        ck("  matches fan", m && tuya_cat_map_matches(a,m,0,0,"fan"));
        ck("  not dry", m && !tuya_cat_map_matches(a,m,0,0,"dry"));
        ck("  it is invalid there", m && (m->flags & TUYA_MAPF_INVALID));
        ck("  its parent's constraint is hvac_mode_switch",
           m && streq(tuya_cat_str(a,a->maps[m->parent].constraint),"hvac_mode_switch"));
    }

    printf("\n%d checks, %d failures\n", ran, f);
    return f != 0;
}
