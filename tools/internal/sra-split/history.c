/*===========================================================================
 *
 *                            PUBLIC DOMAIN NOTICE
 *               National Center for Biotechnology Information
 *
 *  This software/database is a "United States Government Work" under the
 *  terms of the United States Copyright Act.  It was written as part of
 *  the author's official duties as a United States Government employee and
 *  thus cannot be copyrighted.  This software/database is freely available
 *  to the public for use. The National Library of Medicine and the U.S.
 *  Government have not placed any restriction on its use or reproduction.
 *
 *  Although all reasonable efforts have been taken to ensure the accuracy
 *  and reliability of the software and data, the NLM and the U.S.
 *  Government do not and cannot warrant the performance or results that
 *  may be obtained by using this software or data. The NLM and the U.S.
 *  Government disclaim all warranties, express or implied, including
 *  warranties of performance, merchantability or fitness for any particular
 *  purpose.
 *
 *  Please cite the author in any work or product based on this material.
 *
 * ===========================================================================
 *
 */
#include "history.h"

#ifndef _h_klib_out_
#include <klib/out.h>
#endif

#ifndef _h_vdb_database_
#include "vdb/database.h"
#endif

#ifndef _h_vdb_table_
#include "vdb/table.h"
#endif

#ifndef _h_klib_time_
#include "klib/time.h"
#endif

#ifndef _h_klib_printf_
#include "klib/printf.h"
#endif

#ifndef _h_kdb_meta_
#include "kdb/meta.h"
#endif

#ifndef _h_kdb_namelist_
#include "kdb/namelist.h"
#endif

#include "kapp/main.h"

#include "err_msg.h"

static rc_t fill_timestring( char * s, size_t size ) {
    KTime tr;
    rc_t rc;
    KTimeLocal ( &tr, KTimeStamp() );
    rc = string_printf ( s, size, NULL, "%lT", &tr );
    if ( 0 != rc ) {
        ErrMsg( "fill_timestring:string_printf( date/time ) -> %R", rc );
    }
    return rc;
}

static rc_t enter_time( KMDataNode *node, const char * key ) {
    char timestring[ 160 ];
    rc_t rc = fill_timestring( timestring, sizeof timestring );
    if ( 0 == rc ) {
        rc = KMDataNodeWriteAttr( node, key, timestring );
        if ( 0 != rc ) {
            ErrMsg( "enter_time:KMDataNodeWriteAttr( timestring ) -> %R", rc );
        }
    }
    return rc;
}

static rc_t enter_version( KMDataNode *node, const char * key ) {
    char buff[ 32 ];
    rc_t rc = string_printf ( buff, sizeof( buff ), NULL, "%.3V", KAppVersion() );
    if ( 0 != rc ) {
        ErrMsg( "fill_timestring:string_printf( version ) -> %R", rc );
    } else {
        rc = KMDataNodeWriteAttr( node, key, buff );
        if ( 0 != rc ) {
            ErrMsg( "enter_version:KMDataNodeWriteAttr() -> %R", rc );
        }
    }
    return rc;
}

static rc_t enter_date_name_vers( KMDataNode *node ) {
    rc_t rc = enter_time( node, "run" );
    if ( 0 == rc ) {
        rc = KMDataNodeWriteAttr( node, "tool", "sra-split" );
        if ( 0 != rc ) {
            ErrMsg( "enter_date_name_vers:KMDataNodeWriteAttr(tool=sra-split) -> %R", rc );
        } else {
            rc = enter_version ( node, "vers" );
            if ( 0 == rc ) {
                rc = KMDataNodeWriteAttr( node, "build", __DATE__ );
                if ( 0 != rc ) {
                    ErrMsg( "enter_date_name_vers:KMDataNodeWriteAttr(build=_DATE_) -> %R", rc );
                }
            }
        }
    }
    return rc;
}

static uint32_t get_child_count( KMDataNode *node ) {
    uint32_t res = 0;
    KNamelist *names;
    rc_t rc = KMDataNodeListChild( node, &names );
    if ( 0 != rc ) {
        ErrMsg( "get_child_count:KMDataNodeListChild() -> %R", rc );
    } else {
        rc = KNamelistCount( names, &res );
        if ( 0 != rc ) {
            ErrMsg( "get_child_count:KNamelistCount() -> %R", rc );
        }
        KNamelistRelease ( names );
    }
    return res;
}

static rc_t enter_history_node( KMetadata *meta ) {
    KMDataNode *hist_node;
    rc_t rc = KMetadataOpenNodeUpdate( meta, &hist_node, "HISTORY" );
    if ( 0 != rc ) {
        ErrMsg( "enter_history_node:KMetadataOpenNodeUpdate('HISTORY') -> %R", rc );
    } else {
        char event_name[ 32 ];
        uint32_t index = get_child_count( hist_node ) + 1;
        rc = string_printf( event_name, sizeof( event_name ), NULL, "EVENT_%u", index );
        if ( 0 != rc ) {
            ErrMsg( "enter_history_node:string_printf(EVENT_NR) -> %R", rc );
        } else {
            KMDataNode *event_node;
            rc = KMDataNodeOpenNodeUpdate( hist_node, &event_node, "%s", event_name );
            if ( 0 != rc ) {
                ErrMsg( "enter_history_node:KMDataNodeOpenNodeUpdate('EVENT_NR') -> %R", rc );
            } else {
                rc = enter_date_name_vers( event_node );
                KMDataNodeRelease( event_node );
            }
        }
        KMDataNodeRelease( hist_node );
    }
    return rc;
}

static rc_t writeChildNode( KMDataNode *const parent,
                            char const *const name,
                            size_t const size,
                            void const *const data ) {
    KMDataNode *child = NULL;
    rc_t rc = KMDataNodeOpenNodeUpdate( parent, &child, "%s", name );
    if ( 0 != rc ) {
        ErrMsg( "enter_stats_node:KMDataNodeOpenNodeUpdate( '%s' ) -> %R", name, rc );
    } else {
        rc_t rc = KMDataNodeWrite( child, data, size );
        if ( 0 != rc ) {
            ErrMsg( "enter_stats_node:KMDataNodeWrite( '%s' ) -> %R", name, rc );
        }
        KMDataNodeRelease( child );
    }
    return rc;
}

static rc_t enter_stats_node( KMetadata *meta,
                              const p_disposition_counts_t counts ) {
    KMDataNode *stats_node;
    rc_t rc = KMetadataOpenNodeUpdate ( meta, &stats_node, "STATS" );
    if ( 0 != rc ) {
        ErrMsg( "enter_stats_node:KMetadataOpenNodeUpdate( 'STATS' ) -> %R", rc );
    } else {
        rc = KMDataNodeRenameChild( stats_node, "QUALITY", "ORIGINAL_QUALITY" );
        if ( 0 != rc ) {
            ErrMsg( "enter_stats_node:KMDataNodeRenameChild( 'QUALITY' -> 'ORIGINAL_QUALITY' ) -> %R", rc );
        } else {
            KMDataNode * qual_node;
            rc = KMDataNodeOpenNodeUpdate( stats_node, &qual_node, "QUALITY" );
            if ( 0 != rc ) {
                ErrMsg( "enter_stats_node:KMetadataOpenNodeUpdate( 'QUALITY' ) -> %R", rc );
            } else {
                rc = writeChildNode( qual_node, "PHRED_3",
                                     sizeof( counts -> BaseCount[ 1 ] ), &counts -> BaseCount[ 1 ] );
                if ( 0 == rc ) {
                    rc = writeChildNode( qual_node, "PHRED_30",
                                         sizeof( counts -> BaseCount[ 0 ] ), &counts -> BaseCount[ 0 ] );
                }
                KMDataNodeRelease( qual_node );
            }
        }
        if ( 0 == rc ) {
            KMDataNode * changes_node;
            rc = KMDataNodeOpenNodeUpdate( stats_node, &changes_node, "READ_FILTER_CHANGES" );
            if ( 0 != rc ) {
                ErrMsg( "enter_stats_node:KMetadataOpenNodeUpdate( 'READ_FILTER_CHANGES' ) -> %R", rc );
            } else {
                rc = writeChildNode( changes_node, "FILTERED_READS",
                                     sizeof( counts -> Count[ 1 ] ), &counts -> Count[ 1 ] );
                if ( 0 == rc ) {
                    rc = writeChildNode( changes_node, "ORIGINAL_FILTERED_BASES",
                                         sizeof( counts -> BaseCount[ 2 ] ), &counts -> BaseCount[ 2 ] );
                }
                if ( 0 == rc ) {
                    rc = writeChildNode( changes_node, "ORIGINAL_FILTERED_READS",
                                         sizeof( counts -> Count[ 2 ] ), &counts -> Count[ 2 ] );
                }
                if ( 0 == rc ) {
                    rc = writeChildNode( changes_node, "TOTAL_LOW_QUALITY_BASES",
                                         sizeof( counts -> BaseCount[ 3 ] ), &counts -> BaseCount[ 3 ] );
                }
                if ( 0 == rc ) {
                    rc = writeChildNode( changes_node, "TOTAL_LOW_QUALITY_READS",
                                         sizeof( counts -> Count[ 3 ] ), &counts -> Count[ 3 ] );
                }
                if ( 0 == rc ) {
                    rc = writeChildNode( changes_node, "FRONT_LOW_QUALITY_BASES",
                                         sizeof( counts -> BaseCount[ 4 ] ), &counts -> BaseCount[ 4 ] );
                }
                if ( 0 == rc ) {
                    rc = writeChildNode( changes_node, "FRONT_LOW_QUALITY_READS",
                                         sizeof( counts -> Count[ 4 ] ), &counts -> Count[ 4 ] );
                }
                if ( 0 == rc ) {
                    rc = writeChildNode( changes_node, "BACK_LOW_QUALITY_BASES",
                                         sizeof( counts -> BaseCount[ 5 ] ), &counts -> BaseCount[ 5 ] );
                }
                if ( 0 == rc ) {
                    rc = writeChildNode( changes_node, "BACK_LOW_QUALITY_READS",
                                         sizeof( counts -> Count[ 5 ] ), &counts -> Count[ 5 ] );
                }


                KMDataNodeRelease( changes_node );
            }
        }
        KMDataNodeRelease ( stats_node );
    }
    return rc;
}

rc_t enter_history_entry( VDBManager * mgr,
                          const char * src,
                          const p_disposition_counts_t counts ) {
    VDatabase * db;
    rc_t rc = VDBManagerOpenDBUpdate( mgr, &db, NULL, "%s", src );
    if ( 0 != rc ) {
        ErrMsg( "VDBManagerOpenDBUpdate( %s ) -> %R", src, rc );
    } else {
        VTable * tbl;
        rc = VDatabaseOpenTableUpdate( db, &tbl, "SEQUENCE" );
        VDatabaseRelease( db );
        if ( 0 != rc ) {
            ErrMsg( "VDatabaseOpenTableUpdate( %s, SEQUENCE ) -> %R", src, rc );
        } else {
            KMetadata * meta;
            rc = VTableOpenMetadataUpdate( tbl, &meta );
            VTableRelease( tbl );
            if ( 0 != rc ) {
                ErrMsg( "VTableOpenMetadataUpdate( %s, SEQUENCE ) -> %R", src, rc );
            } else {
                rc = enter_history_node( meta );
                if ( 0 == rc ) {
                    rc = enter_stats_node( meta, counts );
                }
                KMetadataRelease( meta );
            }
        }
    }
    return rc;
}
