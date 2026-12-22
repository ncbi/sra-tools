#! /bin/env bash

ACC="SRR25616912"
SRC="/mnt/data/SRA/ACC/TABLES_flat/$ACC"
SRC_UNKAR="$ACC"
DST="SRR25616912.sra.vdbcache"
DST_DIR="$DST.dir"
TOOL="$HOME/ncbi-outdir/sra-tools/linux/gcc/x86_64/dbg/bin/sra-split"
ORG_QUALITY="qual.org"
CACHE_QUALITY="qual.cached"
ORG_FILTER="filter.org"
CACHE_FILTER="filter.cached"
REPORT_FILE="report.txt"

make clean
make

#remove previous output
chmod -R +w $SRC_UNKAR
rm -rf $DST $DST_DIR $ORG_QUALITY $CACHE_QUALITY $ORG_FILTER $CACHE_FILTER $SRC_UNKAR
printf "previous output removed\n\n"

#unkar the source
printf "start to unkar the source ($SRC)\n"
kar -x $SRC -d $SRC_UNKAR
chmod -R +w $SRC_UNKAR
vdb-unlock ./$SRC_UNKAR
printf "done\n\n"

#perform the sra-split...
printf "start running $TOOL \n"
$TOOL --src ./$SRC_UNKAR --dst $DST_DIR --rep $REPORT_FILE
printf "done\n\n"

#convert output ( vdb-cache-file ) into single file
printf "start to kar the output into $DST\n"
kar -d $DST_DIR -c $DST
printf "done\n\n"

#remove temp. output-dir
rm -rf $DST_DIR

printf "start to vdb-dump org QUALITY ($SRC)\n"
vdb-dump $SRC -C QUALITY -f tab > $ORG_QUALITY
printf "start to vdb-dump cached QUALITY ($DST)\n"
vdb-dump $DST -C QUALITY_CACHE -f tab > $CACHE_QUALITY
diff -qs --color=always $ORG_QUALITY $CACHE_QUALITY
printf "\n\n"
rm $ORG_QUALITY $CACHE_QUALITY

printf "start to vdb-dump org READ-FILTER ($SRC)\n"
vdb-dump $SRC -C READ_FILTER -f tab -n > $ORG_FILTER
printf "start to vdb-dump cached READ-FILTER ($DST)\n"
vdb-dump $DST -C READ_FILTER_CACHE -f tab > $CACHE_FILTER
diff -qs --color=always $ORG_FILTER $CACHE_FILTER
printf "\n\n"
rm $ORG_FILTER $CACHE_FILTER

kdbmeta ./$SRC_UNKAR -T SEQUENCE HISTORY
kdbmeta ./$SRC_UNKAR -T SEQUENCE STATS
