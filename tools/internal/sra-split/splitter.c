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
#include "splitter.h"

#ifndef _h_vdb_database_
#include "vdb/database.h"
#endif

#ifndef _h_vdb_table_
#include "vdb/table.h"
#endif

#ifndef _h_vdb_vdb_priv_
#include "vdb/vdb-priv.h"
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

#include "reader.h"
#include "writer.h"
#include "err_msg.h"

typedef struct parallel_splitter_t {
    p_parallel_reader_t reader;
    p_parallel_writer_t writer;

} parallel_splitter_t;
typedef struct parallel_splitter_t* p_parallel_splitter_t;

static rc_t parallel_splitter_destroy( p_parallel_splitter_t self ){
    rc_t rc = 0;
    if ( NULL != self ) {
        destroy_parallel_writer( self -> writer );
        destroy_parallel_reader( self -> reader );
        free( self );
    }
    return rc;
}

static rc_t make_parallel_splitter( p_parallel_splitter_t * self,
                                    VDBManager * mgr,
                                    const char * src,
                                    const char * dst ){
    rc_t rc = 0;
    p_parallel_splitter_t o = NULL;
    o = calloc( 1, sizeof( parallel_splitter_t ) );
    if ( NULL == o ) {
        rc = RC( rcExe, rcNoTarg, rcAllocating, rcMemory, rcExhausted );
    } else {
        rc = make_parallel_reader( &( o -> reader ), mgr, src );
        if ( 0 == rc ) {
            rc = make_parallel_writer( &( o -> writer ), mgr, dst );
        }
    }
    if ( 0 == rc ) {
        *self = o;
    } else {
       *self = NULL;
        parallel_splitter_destroy( o );
    }
    return rc;
}

static rc_t parallel_splitter_run( p_parallel_splitter_t splitter ) {
    rc_t rc = 0;
    while ( 0 == rc && ! parallel_reader_done( splitter -> reader ) ) {
        uint8_t * quality;
        uint32_t quality_len;
        rc = parallel_reader_get_quality( splitter -> reader, &quality, &quality_len );
        if ( 0 == rc ) {
            uint8_t * filter;
            uint32_t filter_len;
            rc = parallel_reader_get_filter( splitter -> reader, &filter, &filter_len );
            if ( 0 == rc ) {
                int64_t row_id = parallel_reader_get_row_id( splitter -> reader );
                rc = write_parallel_writer( splitter -> writer, row_id, quality, quality_len, filter, filter_len );
                if ( 0 == rc ) {
                    parallel_reader_next( splitter -> reader );
                }
            }
        }
    }
    return rc;
}

rc_t split_parallel( VDBManager * mgr, const char * src, const char * dst ) {
    p_parallel_splitter_t splitter;
    rc_t rc = make_parallel_splitter( &splitter, mgr, src, dst );
    if ( 0 == rc ) {
        rc = parallel_splitter_run( splitter );
        parallel_splitter_destroy( splitter );
    }
    return rc;
}

/***************************************************************************/

typedef struct serial_splitter_t {
    p_serial_reader_t reader;
    p_serial_writer_t writer;

} serial_splitter_t;
typedef struct serial_splitter_t* p_serial_splitter_t;

static rc_t destroy_serial_splitter( p_serial_splitter_t self ){
    rc_t rc = 0;
    if ( NULL != self ) {
        rc = destroy_serial_writer( self -> writer );
        if ( 0 == rc ) {
            rc = destroy_serial_reader( self -> reader );
        }
        free( self );
    }
    return rc;
}

static rc_t make_serial_splitter( p_serial_splitter_t *self, VDBManager * mgr, const char * src, const char * dst ) {
    rc_t rc = 0;
    p_serial_splitter_t o = calloc( 1, sizeof( serial_splitter_t ) );
    if ( NULL == o ) {
        rc = RC( rcExe, rcNoTarg, rcAllocating, rcMemory, rcExhausted );
    } else {
        rc = make_serial_reader( &( o -> reader ), mgr, src );
        if ( 0 == rc ) {
            rc = make_serial_writer( &( o -> writer ), mgr, dst );
        }
    }
    if ( 0 == rc ) {
        *self = o;
    } else {
        *self = NULL;
        destroy_serial_splitter( o );
    }
    return rc;
}

static rc_t col_copy_loop( p_col_reader_t reader, p_col_writer_t writer ) {
    rc_t rc = 0;
    while ( 0 == rc && ! col_reader_done( reader ) ) {
        uint8_t * data;
        uint32_t len;
        rc = col_reader_get( reader, &data, &len );
        if ( 0 == rc ) {
            int64_t row_id = col_reader_get_row_id( reader );
            rc = write_col_writer( writer, row_id, data, len );
            if ( 0 == rc ) {
                col_reader_next( reader );
            }
        }
    }
    return rc;
}

static rc_t copy_column( p_serial_splitter_t splitter, const char * src, const char * dst ) {
    p_col_reader_t col_reader;
    rc_t rc = make_col_reader( &col_reader, splitter -> reader, src );
    if ( 0 == rc ) {
        p_col_writer_t col_writer;
        rc = make_col_writer( &col_writer, splitter -> writer, dst );
        if ( 0 == rc ) {
            rc = col_copy_loop( col_reader, col_writer );
            destroy_col_writer( col_writer );
        }
        destroy_col_reader( col_reader );
    }
    return rc;
}

rc_t split_serial( VDBManager * mgr, const char * src, const char * dst ) {
    p_serial_splitter_t splitter;
    rc_t rc = make_serial_splitter( &splitter, mgr, src, dst );
    if ( 0 == rc ) {
        rc = copy_column( splitter, "QUALITY", "QUALITY_CACHE" );
        if ( 0 == rc ) {
            rc = copy_column( splitter, "READ_FILTER", "READ_FILTER_CACHE" );
        }
        destroy_serial_splitter( splitter );
    }
    return rc;
}

rc_t remove_column( VDBManager * mgr, const char * src, const char * column1, const char * column2 ) {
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
            KNamelist * columns;
            rc = VTableListPhysColumns( tbl, &columns );
            if ( 0 != rc ) {
                ErrMsg( "VTableListPhysColumns( %s, SEQUENCE ) -> %R", src, rc );
            } else {
                if ( KNamelistContains( columns, column1 ) ) {
                    rc = VTableDropColumn( tbl, column1 );
                    if ( 0 != rc ) {
                        ErrMsg( "VTableDropColumn( %s ) -> %R", column1, rc );
                    }
                } else {
                    if ( KNamelistContains( columns, column2 ) ) {
                        rc = VTableDropColumn( tbl, column2 );
                        if ( 0 != rc ) {
                            ErrMsg( "VTableDropColumn( %s ) -> %R", column2, rc );
                        }
                    } else {
                        rc = RC( rcExe, rcNoTarg, rcListing, rcItem, rcNotFound );
                        ErrMsg( "Droping column( %s|%s ) -> %R", column1, column2, rc );
                    }
                }
                KNamelistRelease( columns );
            }
            VTableRelease( tbl );
        }
    }
    return rc;
}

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
        rc = KMDataNodeWriteAttr ( node, key, timestring );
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
        rc = KMDataNodeWriteAttr ( node, key, buff );
        if ( 0 != rc ) {
            ErrMsg( "enter_version:KMDataNodeWriteAttr() -> %R", rc );
        }
    }
    return rc;
}

static rc_t enter_date_name_vers( KMDataNode *node ) {
    rc_t rc = enter_time( node, "run" );
    if ( 0 == rc ) {
        rc = KMDataNodeWriteAttr ( node, "tool", "sra-split" );
        if ( 0 != rc ) {
            ErrMsg( "enter_date_name_vers:KMDataNodeWriteAttr(tool=sra-split) -> %R", rc );
        } else {
            rc = enter_version ( node, "vers" );
            if ( 0 == rc ) {
                rc = KMDataNodeWriteAttr ( node, "build", __DATE__ );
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
    rc_t rc = KMDataNodeListChild ( node, &names );
    if ( 0 != rc ) {
        ErrMsg( "get_child_count:KMDataNodeListChild() -> %R", rc );
    } else {
        rc = KNamelistCount ( names, &res );
        if ( 0 != rc ) {
            ErrMsg( "get_child_count:KNamelistCount() -> %R", rc );
        }
        KNamelistRelease ( names );
    }
    return res;
}

static rc_t enter_history_node( KMetadata *meta ) {
    KMDataNode *hist_node;
    rc_t rc = KMetadataOpenNodeUpdate ( meta, &hist_node, "HISTORY" );
    if ( 0 != rc ) {
        ErrMsg( "enter_vdbcopy_node:KMetadataOpenNodeUpdate('HISTORY') -> %R", rc );
    } else {
        char event_name[ 32 ];
        uint32_t index = get_child_count( hist_node ) + 1;
        rc = string_printf ( event_name, sizeof( event_name ), NULL, "EVENT_%u", index );
        if ( 0 != rc ) {
            ErrMsg( "enter_vdbcopy_node:string_printf(EVENT_NR) -> %R", rc );
        } else {
            KMDataNode *event_node;
            rc = KMDataNodeOpenNodeUpdate ( hist_node, &event_node, "%s", event_name );
            if ( 0 != rc ) {
                ErrMsg( "enter_vdbcopy_node:KMDataNodeOpenNodeUpdate('EVENT_NR') -> %R", rc );
            } else {
                rc = enter_date_name_vers( event_node );
                KMDataNodeRelease ( event_node );
            }
        }
        KMDataNodeRelease ( hist_node );
    }
    return rc;
}

rc_t enter_history_entry( VDBManager * mgr, const char * src ) {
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
                KMetadataRelease( meta );
            }
        }
    }
    return rc;
}
