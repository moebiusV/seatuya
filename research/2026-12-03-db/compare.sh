#! /bin/sh
# compare.sh -- the catalogue made from db/ against the one made from tuya-local's YAML
# (with device_extra/), both modes, every file.  gencat --yaml and device_extra/ were removed
# in the commit after the one that switched the build to db/; run this at that commit
# (git checkout <it> -- tools/gencat.c device_extra && make tools/gencat) to repeat it.
# Run from the top directory; WORK is any empty directory.
set -e
WORK=${1:?usage: compare.sh WORK}
DEV=vendor/tuya-local/custom_components/tuya_local/devices
mkdir -p "$WORK/yaml" "$WORK/db" "$WORK/yamlcat" "$WORK/dbcat"
tools/gencat --yaml -x device_extra "$DEV" "$WORK/yaml"
tools/gencat db "$WORK/db"
tools/gencat --yaml -x device_extra --by-category "$DEV" "$WORK/yamlcat"
tools/gencat --by-category db "$WORK/dbcat"
n=0
for d in yaml:db yamlcat:dbcat; do
	a=${d%:*} b=${d#*:}
	for f in "$WORK/$a"/*.c; do
		cmp -s "$f" "$WORK/$b/$(basename "$f")" || { echo "differs: $f"; n=$((n+1)); }
	done
	[ "$(ls "$WORK/$a" | wc -l)" = "$(ls "$WORK/$b" | wc -l)" ] || { echo "file counts differ: $a $b"; n=$((n+1)); }
done
echo "$n files differ"
