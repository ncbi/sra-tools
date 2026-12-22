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
#include "kfc/rc.h"
#include "vdb/table.h"

#include <stdarg.h>
#include <stdint.h>

#ifndef _h_vdb_database_
#include <vdb/database.h>
#endif

#ifndef _h_vdb_cursor_
#include <vdb/cursor.h>
#endif

#define IDX_LEN 10

typedef struct reader_t {
    const VCursor * cur;
    uint32_t idx[ IDX_LEN ];
} reader_t;

rc_t destroy_reader( const p_reader_t self ) {
    rc_t rc = 0;
    if ( NULL != self ) {
        rc = VCursorRelease( self -> cur );
        free( self );
    }
    return rc;
}

rc_t make_reader( p_reader_t * self, VDBManager * mgr, const char * src, int col_count, ... ) {
    rc_t rc = 0;
    p_reader_t o = calloc( 1, sizeof( *o ) );
    if ( NULL == o ) {
        rc = RC( rcExe, rcNoTarg, rcAllocating, rcMemory, rcExhausted );
    } else {
        const VDatabase * db;
        rc = VDBManagerOpenDBRead( mgr, &db, NULL, "%s", src );
        if ( 0 != rc ) {
            ErrMsg( "VDBManagerOpenDBRead( %s ) -> %R", src, rc );
        } else {
            const VTable * tbl;
            rc = VDatabaseOpenTableRead( db, &tbl, "SEQUENCE" );
            VDatabaseRelease( db );
            if ( 0 != rc ) {
                ErrMsg( "VDatabaseOpenTableRead( %s ) -> %R", src, rc );
            } else {
                rc = VTableCreateCachedCursorRead( tbl, &( o -> cur ), 1024 * 1024 );
                VTableRelease( tbl );
                if ( 0 != rc ) {
                    ErrMsg( "VTableCreateCachedCursorRead( %s ) -> %R", src, rc );
                } else {
                    if ( col_count >= IDX_LEN ) {
                        rc = RC( rcExe, rcNoTarg, rcAllocating, rcOffset, rcOutofrange );
                        ErrMsg( "too many columns requested( %u ) -> %R", col_count, rc );
                    } else {
                        va_list args;
                        va_start( args, col_count );
                        for ( int col_idx = 0; 0 == rc && col_idx < col_count; col_idx++ ) {
                            const char * column_name = va_arg( args, const char * );
                            rc = VCursorAddColumn( o -> cur, &( o -> idx[ col_idx ] ), column_name );
                            if ( 0 != rc ) {
                                ErrMsg( "VCursorAddColumn( %s ) -> %R", column_name, rc );
                            }
                        }
                        va_end( args );
                        if ( 0 == rc ) {
                            rc = VCursorOpen( o -> cur );
                            if ( 0 != rc ) {
                                ErrMsg( "VCursorOpen() -> %R", rc );
                            }
                        }
                    }
                }
            }
        }
    }
    if ( 0 == rc ) {
        *self = o;
    } else {
        *self = NULL;
        destroy_reader( o );
    }
    return rc;
}

rc_t reader_range( p_reader_t self, uint32_t col_idx, p_row_range_t range ) {
    rc_t rc = 0;
    if ( col_idx >= IDX_LEN ) {
        rc = RC( rcExe, rcNoTarg, rcReading, rcOffset, rcOutofrange );
        ErrMsg( "column index out of range( %u ) -> %R", col_idx, rc );
    } else {
        rc = VCursorIdRange( self -> cur, self -> idx[ col_idx ], &( range -> start ), &( range -> count ) );
        if ( 0 != rc ) {
            ErrMsg( "VCursorIdRange() -> %R", rc );
        }
    }
    return rc;
}

rc_t reader_get_u8( const p_reader_t self, uint32_t col_idx, int64_t row_id, p_u8_slice_t slice ) {
    rc_t rc = 0;
    if ( col_idx >= IDX_LEN ) {
        rc = RC( rcExe, rcNoTarg, rcReading, rcOffset, rcOutofrange );
        ErrMsg( "column index out of range( %u ) -> %R", col_idx, rc );
    } else {
        uint32_t elem_bits, boff, len;
        const void* ptr;
        rc = VCursorCellDataDirect( self -> cur,
                                    row_id,
                                    self -> idx[ col_idx ],
                                    &elem_bits,
                                    &ptr,
                                    &boff,
                                    &len );
        if ( 0 != rc ) {
            ErrMsg( "VCursorCellDataDirect( idx = %u, row = %u ) -> %R", self -> idx[ col_idx ], row_id, rc );
        } else {
            if ( 8 != elem_bits ) {
                rc = RC( rcExe, rcNoTarg, rcReading, rcMemory, rcInvalid );
                ErrMsg( "VCursorCellDataDirect( idx = %u, row = %u ) -> %R", self -> idx[ col_idx ], row_id, rc );
            } else {
                slice -> data = ( uint8_t * )ptr;
                slice -> len  = len;
            }
        }
    }
    return rc;
}

rc_t reader_get_u32( const p_reader_t self, uint32_t col_idx, int64_t row_id, p_u32_slice_t slice ) {
    rc_t rc = 0;
    if ( col_idx >= IDX_LEN ) {
        rc = RC( rcExe, rcNoTarg, rcReading, rcOffset, rcOutofrange );
        ErrMsg( "column index out of range( %u ) -> %R", col_idx, rc );
    } else {
        uint32_t elem_bits, boff, len;
        const void* ptr;
        rc = VCursorCellDataDirect( self -> cur,
                                    row_id,
                                    self -> idx[ col_idx ],
                                    &elem_bits,
                                    &ptr,
                                    &boff,
                                    &len );
        if ( 0 != rc ) {
            ErrMsg( "VCursorCellDataDirect( idx = %u, row = %u ) -> %R", self -> idx[ col_idx ], row_id, rc );
        } else {
            if ( 32 != elem_bits ) {
                rc = RC( rcExe, rcNoTarg, rcReading, rcMemory, rcInvalid );
                ErrMsg( "VCursorCellDataDirect( idx = %u, row = %u ) -> %R", self -> idx[ col_idx ], row_id, rc );
            } else {
                slice -> data = ( uint32_t * )ptr;
                slice -> len = len;
            }
        }
    }
    return rc;
}
