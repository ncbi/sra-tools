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

make clean
make

#remove previous output
chmod -R +w $SRC_UNKAR
rm -rf $DST $DST_DIR $ORG_QUALITY $CACHE_QUALITY $ORG_FILTER $CACHE_FILTER $SRC_UNKAR

#unkar the source
kar -x $SRC -d $SRC_UNKAR
chmod -R +w $SRC_UNKAR
vdb-unlock ./$SRC_UNKAR

#perform the sra-split...
$TOOL --src ./$SRC_UNKAR --dst $DST_DIR

#convert output ( vdb-cache-file ) into single file
kar -d $DST_DIR -c $DST

#remove temp. output-dir
rm -rf $DST_DIR

vdb-dump $SRC -C QUALITY -f tab > $ORG_QUALITY
vdb-dump $DST -C QUALITY_CACHE -f tab > $CACHE_QUALITY
diff -qs $ORG_QUALITY $CACHE_QUALITY
vdb-dump $SRC -C READ_FILTER -f tab -n > $ORG_FILTER
vdb-dump $DST -C READ_FILTER_CACHE -f tab > $CACHE_FILTER
diff -qs $ORG_FILTER $CACHE_FILTER

kdbmeta ./$SRC_UNKAR -T SEQUENCE | grep EVENT
