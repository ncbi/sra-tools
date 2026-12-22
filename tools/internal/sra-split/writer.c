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

#include "writer.h"
#include "err_msg.h"
#include "kfs/directory.h"
#include "kfs/file.h"
#include "slice.h"

#ifndef _h_klib_printf_
#include <klib/printf.h>
#endif

#ifndef _h_vdb_schema_
#include <vdb/schema.h>
#endif

#ifndef _h_vdb_database_
#include <vdb/database.h>
#endif

#ifndef _h_vdb_table_
#include <vdb/table.h>
#endif

#ifndef _h_vdb_cursor_
#include <vdb/cursor.h>
#endif

const char * schema_txt = "version 2; "
    "include 'vdb/vdb.vschema';"
    "table SUB_TAB #1.0 { "
        "column <U8> zip_encoding QUALITY_CACHE; "
        "column <U8> zip_encoding READ_FILTER_CACHE; "
        "column <U8> zip_encoding TMP_FILTER; "
        "column default limit = 14310720;"
    " }; "
    "database MAIN_DB #1.0 { table SUB_TAB #1 SEQUENCE; };";

static rc_t make_schema( VDBManager * mgr, VSchema ** schema ) {
    rc_t rc = VDBManagerMakeSchema( mgr, schema );
    if ( 0 != rc ) {
        ErrMsg( "VDBManagerMakeSchema() -> %R", rc );
    } else {
        size_t len = string_size( schema_txt );
        rc = VSchemaParseText( *schema, "internal", schema_txt, len );
        if ( 0 != rc ) {
            ErrMsg( "VSchemaParseText() -> %R", rc );
        }
    }
    return rc;
}

static rc_t make_database( VDBManager * mgr, VSchema * schema, const char * dst, VDatabase ** db ) {
    KCreateMode cmode = kcmInit | kcmParents | kcmMD5;
    rc_t rc = VDBManagerCreateDB( mgr, db, schema, "MAIN_DB", cmode, dst );
    VSchemaRelease( schema );
    if ( 0 != rc ) {
        ErrMsg( "VDBManagerCreateDB( %s ) -> %R", dst, rc );
    } else {
        rc = VDatabaseColumnCreateParams( *db, cmode, kcsMD5, 0 );
        if ( 0 != rc ) {
            ErrMsg( "VDatabaseColumnCreateParams( %s ) -> %R", dst, rc );
            VDatabaseRelease( *db );
        }
    }
    return rc;
}

static rc_t open_database( VDBManager * mgr, const char * dst, VDatabase ** db ) {
    KCreateMode cmode = kcmInit | kcmParents | kcmMD5;
    rc_t rc = VDBManagerOpenDBUpdate( mgr, db, NULL, dst, cmode, dst );
    if ( 0 != rc ) {
        ErrMsg( "VDBManagerOpenDBUpdate( %s ) -> %R", dst, rc );
    }
    return rc;
}

static rc_t make_table( VDatabase * db, VTable ** tbl, const char * dst ) {
    rc_t rc = VDatabaseCreateTable( db, tbl, "SEQUENCE", kcsMD5, "SEQUENCE" );
    VDatabaseRelease( db );
    if ( 0 != rc ) {
        ErrMsg( "VDatabaseCreateTable( %s ) -> %R", dst, rc );
    }
    return rc;
}

static rc_t open_table( VDatabase * db, VTable ** tbl, const char * dst ) {
    rc_t rc = VDatabaseOpenTableUpdate( db, tbl, "SEQUENCE", kcsMD5, "SEQUENCE" );
    VDatabaseRelease( db );
    if ( 0 != rc ) {
        ErrMsg( "VDatabaseCreateTable( %s ) -> %R", dst, rc );
    }
    return rc;
}

/***************************************************************************/

#define IDX_LEN 10

typedef struct writer_t {
    VCursor * cur;
    uint32_t idx[ IDX_LEN ];
} writer_t;

rc_t make_writer( p_writer_t *self, VDBManager * mgr, const char * dst, int n, ... ) {
    rc_t rc = 0;
    p_writer_t o = calloc( 1, sizeof( *o ) );
    if ( NULL == o ) {
        rc = RC( rcExe, rcNoTarg, rcAllocating, rcMemory, rcExhausted );
    } else {
        VSchema * schema;
        rc = make_schema( mgr, &schema );
        if ( 0 == rc ) {
            VDatabase * db;
            rc = make_database( mgr, schema, dst, &db );
            if ( 0 == rc ) {
                VTable * tbl;
                rc = make_table( db, &tbl, "SEQUENCE" );
                if ( 0 == rc ) {
                    rc = VTableCreateCursorWrite( tbl, &( o -> cur ), kcmInsert );
                    VTableRelease( tbl );
                    if ( 0 != rc ) {
                        ErrMsg( "VTableCreateCursorWrite( SEQUENCE ) -> %R", rc );
                    } else {
                        if ( n >= IDX_LEN ) {
                            rc = RC( rcExe, rcNoTarg, rcAllocating, rcOffset, rcOutofrange );
                            ErrMsg( "too many columns requested( %u ) -> %R", n, rc );
                        } else {
                            va_list args;
                            va_start( args, n );
                            for ( int i = 0; 0 == rc && i < n; i++ ) {
                                const char * column = va_arg( args, const char * );
                                rc = VCursorAddColumn( o -> cur, &( o -> idx[ i ] ), column );
                                if ( 0 != rc ) {
                                    ErrMsg( "VCursorAddColumn( %s ) -> %R", column, rc );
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
    }
    if ( 0 == rc ) {
        *self = o;
    } else {
        *self = NULL;
        destroy_writer( o );
    }
    return rc;
}

rc_t make_rewriter( p_writer_t *self, VDBManager * mgr, const char * dst, int n, ... ) {
    rc_t rc = 0;
    p_writer_t o = calloc( 1, sizeof( *o ) );
    if ( NULL == o ) {
        rc = RC( rcExe, rcNoTarg, rcAllocating, rcMemory, rcExhausted );
    } else {
        VDatabase * db;
        rc = open_database( mgr, dst, &db );
        if ( 0 == rc ) {
            VTable * tbl;
            rc = open_table( db, &tbl, "SEQUENCE" );
            if ( 0 == rc ) {
                rc = VTableCreateCursorWrite( tbl, &( o -> cur ), kcmInsert );
                VTableRelease( tbl );
                if ( 0 != rc ) {
                    ErrMsg( "VTableCreateCursorWrite( SEQUENCE ) -> %R", rc );
                } else {
                    if ( n >= IDX_LEN ) {
                        rc = RC( rcExe, rcNoTarg, rcAllocating, rcOffset, rcOutofrange );
                        ErrMsg( "too many columns requested( %u ) -> %R", n, rc );
                    } else {
                        va_list args;
                        va_start( args, n );
                        for ( int i = 0; 0 == rc && i < n; i++ ) {
                            const char * column = va_arg( args, const char * );
                            rc = VCursorAddColumn( o -> cur, &( o -> idx[ i ] ), column );
                            if ( 0 != rc ) {
                                ErrMsg( "VCursorAddColumn( %s ) -> %R", column, rc );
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
        destroy_writer( o );
    }
    return rc;
}

rc_t destroy_writer( p_writer_t self ) {
    rc_t rc = 0;
    if ( NULL != self ) {
        rc = VCursorCommit( self -> cur );
        if ( 0 != rc ) {
            ErrMsg( "VCursorCommit() -> %R", rc );
        } else {
            rc = VCursorRelease( self -> cur );
            if ( 0 != rc ) {
                ErrMsg( "VCursorRelease() -> %R", rc );
            }
        }
        free( self );
    }
    return rc;
}

rc_t writer_open_row( p_writer_t self, int64_t row_id ) {
    rc_t rc = VCursorOpenRow( self -> cur );
    if ( 0 != rc ) {
        ErrMsg( "VCursorOpenRow( #%ld ) -> %R", row_id, rc );
    }
    return rc;
}

rc_t writer_writeu8( p_writer_t self, int64_t row_id, uint32_t idx, p_u8_slice_t data ) {
    rc_t rc = 0;
    if ( idx >= IDX_LEN ) {
        rc = RC( rcExe, rcNoTarg, rcReading, rcOffset, rcOutofrange );
        ErrMsg( "column index out of range( %u ) -> %R", idx, rc );
    } else {
        rc = VCursorWrite( self -> cur,
                           self -> idx[ idx ],
                           8, /* elem bits */
                           data -> data,
                           0, /* bit-offset */
                           data -> len );
        if ( 0 != rc ) {
            ErrMsg( "VCursorWrite( #%ld ) -> %R", row_id, rc );
        };
    }
    return rc;
}

rc_t writer_close_row( p_writer_t self, int64_t row_id ) {
    rc_t rc = VCursorCommitRow( self -> cur );
    if ( 0 != rc ) {
        ErrMsg( "VCursorCommitRow() #%ld ) -> %R", row_id, rc );
    } else {
        rc = VCursorCloseRow( self -> cur );
        if ( 0 != rc ) {
            ErrMsg( "VCursorCloseRow() #%ld ) -> %R", row_id, rc );
        }
    }
    return rc;
}

/***************************************************************************/

typedef struct report_t {
    KFile * f;
    uint64_t pos;
} report_t;

rc_t make_report( p_report_t *self, KDirectory * dir, const char * path ) {
    rc_t rc = 0;
    p_report_t o = calloc( 1, sizeof( *o ) );
    if ( NULL == o ) {
        rc = RC( rcExe, rcNoTarg, rcAllocating, rcMemory, rcExhausted );
    } else {
        rc = KDirectoryCreateFile( dir, &( o -> f ), false, 0664, kcmInit, path );
        if ( 0 != rc ) {
            ErrMsg( "KDirectoryCreateFile( '%s' ) -> %R", path, rc );
        }
    }
    if ( 0 == rc ) {
        *self = o;
    } else {
        *self = NULL;
        destroy_report( o );
    }
    return rc;
}

rc_t destroy_report( p_report_t self ) {
    rc_t rc = 0;
    if ( NULL != self ) {
        rc = KFileRelease( self -> f );
        if ( 0 != rc ) {
            ErrMsg( "KFileRelease() -> %R", rc );
        }
        free( self );
    }
    return rc;
}

rc_t write_report( p_report_t self, const char * fmt, ... ) {
    rc_t rc = 0;
    if ( NULL != self && NULL != fmt ) {
        char buffer[ 4096 ];
        size_t num_writ1, num_writ2;

        va_list list;
        va_start( list, fmt );
        rc = string_vprintf( buffer, sizeof buffer, &num_writ1, fmt, list );
        if ( 0 == rc ) {
            rc = KFileWriteAll( self -> f, self -> pos, buffer, num_writ1, &num_writ2 );
            if ( 0 == rc ) {
                self -> pos += num_writ2;
            }
        }
        va_end( list );
    }
    return rc;
}
