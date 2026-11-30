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

#include "reader.h"
#include "err_msg.h"

#ifndef _h_vdb_database_
#include <vdb/database.h>
#endif

#ifndef _h_vdb_table_
#include <vdb/table.h>
#endif

#ifndef _h_vdb_cursor_
#include <vdb/cursor.h>
#endif

typedef struct parallel_reader_t {
    const VCursor * cur;
    uint32_t quality_idx;
    uint32_t filter_idx;
    int64_t first;
    uint64_t count;
    int64_t row_id;
    uint64_t id;
} parallel_reader_t;

static rc_t make_database( VDBManager * mgr, const VDatabase ** db, const char * src ) {
    rc_t rc = VDBManagerOpenDBRead( mgr, db, NULL, "%s", src );
    if ( 0 != rc ) {
        ErrMsg( "VDBManagerOpenDBRead( %s ) -> %R", src, rc );
    }
    return rc;
}

static rc_t make_table( const VDatabase * db, const VTable ** tbl, const char * src ) {
    rc_t rc = VDatabaseOpenTableRead( db, tbl, "SEQUENCE" );
    if ( 0 != rc ) {
        ErrMsg( "VDatabaseOpenTableRead( %s ) -> %R", src, rc );
    }
    return rc;
}

static rc_t make_cursor( p_parallel_reader_t reader, const VTable * tbl, const char * src ) {
    rc_t rc = VTableCreateCachedCursorRead( tbl, &( reader -> cur ), 1024 * 1024 );
    if ( 0 != rc ) {
        ErrMsg( "VTableCreateCachedCursorRead( %s ) -> %R", src, rc );
    } else {
        rc = VCursorAddColumn( reader -> cur, &( reader -> quality_idx ), "QUALITY" );
        if ( 0 != rc ) {
            ErrMsg( "VCursorAddColumn( %s, QUALITY ) -> %R", src, rc );
        } else {
            rc = VCursorAddColumn( reader -> cur, &( reader -> filter_idx ), "READ_FILTER" );
            if ( 0 != rc ) {
                ErrMsg( "VCursorAddColumn( %s, READ_FILTER ) -> %R", src, rc );
            } else {
                rc = VCursorOpen( reader -> cur );
                if ( 0 != rc ) {
                    ErrMsg( "VCursorOpen( %s ) -> %R", src, rc );
                } else {
                    rc = VCursorIdRange( reader -> cur, reader -> quality_idx,
                                         &( reader -> first ), &( reader -> count ) );
                    if ( 0 != rc ) {
                        ErrMsg( "VCursorIdRange( %s ) -> %R", src, rc );
                    } else {
                        reader ->row_id = reader -> first;
                        reader -> id = 0;
                    }
                }
            }
        }
    }
    return rc;
}

rc_t parallel_reader_init( p_parallel_reader_t *reader, VDBManager * mgr, const char * src ) {
    rc_t rc = 0;
    p_parallel_reader_t o = NULL;
    o = calloc( 1, sizeof( parallel_reader_t ) );
    if ( NULL == o ) {
        rc = RC( rcExe, rcNoTarg, rcAllocating, rcMemory, rcExhausted );
    } else {
        const VDatabase * db;
        rc = make_database( mgr, &db, src );
        if ( 0 == rc ) {
            const VTable * tbl;
            rc = make_table( db, &tbl, "SEQUENCE" );
            VDatabaseRelease( db );
            if ( 0 == rc ) {
                rc = make_cursor( o, tbl, src );
                VTableRelease( tbl );
            }
        }
    }
    if ( 0 == rc ) {
        *reader = o;
    } else {
        *reader = NULL;
        if ( NULL != o ) { free( o ); }
    }
    return rc;
}

rc_t parallel_reader_destroy( p_parallel_reader_t reader ) {
    rc_t rc = 0;
    if ( NULL != reader ) {
        rc = VCursorRelease( reader -> cur );
        free( reader );
    }
    return rc;
}

bool parallel_reader_done( p_parallel_reader_t reader ) {
    return ( reader -> id >= reader -> count );
}

int64_t parallel_reader_get_row_id( p_parallel_reader_t reader ) {
    return reader -> row_id;
}

rc_t parallel_reader_get_quality( p_parallel_reader_t reader, uint8_t ** data, uint32_t * len ) {
    uint32_t elem_bits, boff;
    rc_t rc = VCursorCellDataDirect( reader -> cur,
                                     reader -> row_id,
                                     reader -> quality_idx,
                                     &elem_bits,
                                     (const void **)data,
                                     &boff,
                                     len );
    if ( 0 != rc ) {
        ErrMsg( "VCursorCellDataDirect( QUALITY, #%u ) -> %R", reader -> row_id, rc );
    }
    return rc;
}

rc_t parallel_reader_get_filter( p_parallel_reader_t reader, uint8_t ** data, uint32_t * len ){
    uint32_t elem_bits, boff;
    rc_t rc = VCursorCellDataDirect( reader -> cur,
                                     reader -> row_id,
                                     reader -> filter_idx,
                                     &elem_bits,
                                     (const void **)data,
                                     &boff,
                                     len );
    if ( 0 != rc ) {
        ErrMsg( "VCursorCellDataDirect( FILTER, #%u ) -> %R", reader -> row_id, rc );
    }
    return rc;
}

void parallel_reader_next( p_parallel_reader_t reader ) {
    reader -> row_id += 1;
    reader -> id += 1;
}

/***************************************************************************/

typedef struct serial_reader_t {
    const VTable * tbl;
} serial_reader_t;

rc_t serial_reader_init( p_serial_reader_t *reader, VDBManager * mgr, const char * src ) {
    rc_t rc = 0;
    p_serial_reader_t o = NULL;
    o = calloc( 1, sizeof( parallel_reader_t ) );
    if ( NULL == o ) {
        rc = RC( rcExe, rcNoTarg, rcAllocating, rcMemory, rcExhausted );
    } else {
        const VDatabase * db;
        rc = make_database( mgr, &db, src );
        if ( 0 == rc ) {
            rc = make_table( db, &( o -> tbl ), "SEQUENCE" );
            VDatabaseRelease( db );
        }
    }
    if ( 0 == rc ) {
        *reader = o;
    } else {
        *reader = NULL;
        if ( NULL != o ) {
            VTableRelease( o -> tbl );
            free( o );
        }
    }
    return rc;
}

rc_t serial_reader_destroy( p_serial_reader_t reader ) {
    rc_t rc = 0;
    if ( NULL != reader ) {
        rc = VTableRelease( reader -> tbl );
        free( reader );
    }
    return rc;
}

/***************************************************************************/

typedef struct col_reader_t {
    const VCursor * cur;
    uint32_t idx;
    int64_t first;
    uint64_t count;
    int64_t row_id;
    uint64_t id;
} col_reader_t;

rc_t col_reader_init( p_col_reader_t * reader, p_serial_reader_t sr, const char * column ){
    rc_t rc = 0;
    p_col_reader_t o = NULL;
    o = calloc( 1, sizeof( col_reader_t ) );
    if ( NULL == o ) {
        rc = RC( rcExe, rcNoTarg, rcAllocating, rcMemory, rcExhausted );
    } else {
        rc = VTableCreateCachedCursorRead( sr -> tbl, &( o -> cur ), 1024 * 1024 );
        if ( 0 != rc ) {
            ErrMsg( "VTableCreateCachedCursorRead() -> %R", rc );
        } else {
            rc = VCursorAddColumn( o -> cur, &( o -> idx ), column );
            if ( 0 != rc ) {
                ErrMsg( "VCursorAddColumn( %s ) -> %R", column, rc );
            } else {
                rc = VCursorOpen( o -> cur );
                if ( 0 != rc ) {
                    ErrMsg( "VCursorOpen( %s ) -> %R", column, rc );
                } else {
                    rc = VCursorIdRange( o -> cur, o -> idx, &( o -> first ), &( o -> count ) );
                    if ( 0 != rc ) {
                        ErrMsg( "VCursorIdRange( %s ) -> %R", column, rc );
                    } else {
                        o ->row_id = o -> first;
                        o -> id = 0;
                    }
                }
            }
        }
    }
    if ( 0 == rc ) {
        *reader = o;
    } else {
        *reader = NULL;
        if ( NULL != o ) {
            VCursorRelease( o -> cur );
            free( o );
        }
    }
    return rc;
}

rc_t col_reader_destroy( p_col_reader_t reader ) {
    rc_t rc = 0;
    if ( NULL != reader ) {
        rc = VCursorRelease( reader -> cur );
        free( reader );
    }
    return rc;
}

bool col_reader_done( p_col_reader_t reader ) {
    return ( reader -> id >= reader -> count );
}

rc_t col_reader_get( p_col_reader_t reader, uint8_t ** data, uint32_t * len ) {
    uint32_t elem_bits, boff;
    rc_t rc = VCursorCellDataDirect( reader -> cur,
                                     reader -> row_id,
                                     reader -> idx,
                                     &elem_bits,
                                     (const void **)data,
                                     &boff,
                                     len );
    if ( 0 != rc ) {
        ErrMsg( "VCursorCellDataDirect( #%u ) -> %R", reader -> row_id, rc );
    }
    return rc;
}

int64_t col_reader_get_row_id( p_col_reader_t reader ) {
    return reader -> row_id;
}

void col_reader_next( p_col_reader_t reader ) {
    reader -> row_id += 1;
    reader -> id += 1;
}
