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
#include "insdc/insdc.h"
#include "kfc/rc.h"
#include "slice.h"
#include <stdint.h>

#ifndef _h_klib_out_
#include <klib/out.h>
#endif

#ifndef _h_vdb_database_
#include "vdb/database.h"
#endif

#ifndef _h_vdb_table_
#include "vdb/table.h"
#endif

#ifndef _h_vdb_vdb_priv_
#include "vdb/vdb-priv.h"
#endif

#include "insdc/sra.h"

#include "reader.h"
#include "writer.h"
#include "err_msg.h"
#include "history.h"

/***************************************************************************/

static rc_t remove_column( VDBManager * mgr, const char * src, const char * column1, const char * column2 ) {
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

/***************************************************************************/

static rc_t allocate_slice( p_u8_slice_t slice, uint32_t size ) {
    rc_t rc = 0;
    slice -> data = malloc( size );
    if ( NULL != slice -> data ) {
        slice -> len = 0;
        slice -> allocated = size;
    } else {
        rc = RC( rcExe, rcNoTarg, rcAllocating, rcMemory, rcExhausted );
        ErrMsg( "error allocating slice for computed READ_FILTER %R", rc );
    }
    return rc;
}

static void deallocate_slice( p_u8_slice_t slice ) {
    if ( NULL != slice -> data ) { free( slice -> data ); }
}

static rc_t reallocate_slice( p_u8_slice_t slice, uint32_t size ) {
    rc_t rc = 0;
    if ( slice -> allocated < size ) {
        deallocate_slice( slice );
        return allocate_slice( slice, size );
    }
    return rc;
}

typedef enum ReadStatus {
    keep = 0,
    low_quality_count = 1,
    low_quality_back = 2,
    low_quality_front = 4,
    original_filter = 8,
} ReadStatus;

ReadStatus calculate_read_status( p_u8_slice_t quality ) {
    uint32_t len = quality -> len;
    uint32_t under = 0;
    uint32_t lastgood = len;
    uint32_t i;
    ReadStatus reason = keep;

    for ( i = 0; i < len; ++i ) {
        int const qval = quality -> data[ i ];
        if ( qval < 20 ) {
            ++under;
        } else {
            lastgood = i;
        }
    }
    if ( under * 2 > len ) {
        reason |= low_quality_count;
    }
    if ( len <= 10 ) {
        return reason; /* if length <= 10, then rest of rules can't apply */
    }
    if ( lastgood < len - 11 ) {
        reason |= low_quality_back;
    }
    for ( i = 0; i < len; ++ i) {
        int const qval = quality -> data[ i ];
        if ( qval >= 20 )
            break;
        if ( i == 10 ) {
            reason |= low_quality_front;
            break;
        }
    }
    return reason;
}

static void clearCounts( p_disposition_counts_t counts ) {
    for ( uint32_t i = 0; i < 6; ++i ) {
        counts -> Count[ i ] = 0;
        counts ->BaseCount[ i ] = 0;
    }
    counts -> total_changes = 0;
}

static void updateCounts( ReadStatus const status,
                          uint32_t const len,
                          p_disposition_counts_t counts ) {
    if ( status == keep ) {
        counts -> Count[ 0 ] += 1;
        counts -> BaseCount[ 0 ] += len;
    } else {
        counts -> Count[ 1 ] += 1;
        counts -> BaseCount[ 1 ] += len;
    }
    if ( ( status & original_filter ) != 0 ) {
        counts -> Count[ 2 ] += 1;
        counts -> BaseCount[ 2 ] += len;
    }
    if ( ( status & low_quality_count ) != 0 ) {
        counts -> Count[ 3 ] += 1;
        counts -> BaseCount[ 3 ] += len;
    }
    if ( ( status & low_quality_front ) != 0 ) {
        counts -> Count[ 4 ] += 1;
        counts -> BaseCount[ 4 ] += len;
    }
    if ( ( status & low_quality_back ) != 0 ) {
        counts -> Count[ 5 ] += 1;
        counts -> BaseCount[ 5 ] += len;
    }
}

typedef struct row_t {
    u8_slice_t computed_read_filter;
    u8_slice_t quality;
    u8_slice_t read_filter;
    u32_slice_t read_start;
    u32_slice_t read_len;
    u8_slice_t read_type;
    int64_t row_id;
} row_t;
typedef struct row_t* p_row_t;

static rc_t check_equal_len( p_row_t row ) {
    rc_t rc = 0;
    bool valid = ( row -> read_filter . len == row -> read_start . len );
    if ( valid ) { valid = ( row -> read_len . len == row -> read_type . len ); }
    if ( valid ) { valid = ( row -> read_filter . len == row -> read_len . len ); }
    if ( !valid ) {
        rc = RC( rcExe, rcNoTarg, rcListing, rcItem, rcInconsistent );
        ErrMsg( "READ_FILTER,READ_START,READ_LEN,READ_TYPE differ in length at row #%lu", row -> row_id );
    }
    return rc;
}

static rc_t read_row( p_reader_t reader, p_row_t row ) {
    rc_t rc = reader_get_u8( reader, 0, row -> row_id, &( row -> quality ) );
    if ( 0 == rc ) {
        rc = reader_get_u8( reader, 1, row -> row_id, &( row -> read_filter ) );
    }
    if ( 0 == rc ) {
        rc = reader_get_u32( reader, 2, row -> row_id, &( row -> read_start ) );
    }
    if ( 0 == rc ) {
        rc = reader_get_u32( reader, 3, row -> row_id, &( row -> read_len ) );
    }
    if ( 0 == rc ) {
        rc = reader_get_u8( reader, 4, row -> row_id, &( row -> read_type ) );
    }
    return rc;
}

static rc_t write_row( p_writer_t writer, p_row_t row ) {
    rc_t rc = writer_open_row( writer, row -> row_id );
    if ( 0 == rc ) {
        rc = writer_writeu8( writer, row -> row_id, 0, &( row -> quality ) );
    }
    if ( 0 == rc ) {
        rc = writer_writeu8( writer, row -> row_id, 1, &( row -> read_filter ) );
    }
    if ( 0 == rc ) {
        rc = writer_writeu8( writer, row -> row_id, 2, &( row -> computed_read_filter ) );
    }
    if ( 0 == rc ) {
        rc = writer_close_row( writer, row -> row_id );
    }
    return rc;
}

static rc_t slice_quality( p_row_t row, uint32_t read_id, p_u8_slice_t dst ) {
    rc_t rc = 0;
    uint32_t read_start = row -> read_start . data[ read_id ];
    uint32_t read_len   = row -> read_len . data[ read_id ];
    uint32_t qlen  = row -> quality . len;
    if ( ( read_start > qlen ) || ( read_start + read_len > qlen ) ) {
        rc = RC( rcExe, rcNoTarg, rcAllocating, rcItem, rcOutofrange );
        ErrMsg( "READ #%u for row #%lu -> %R", read_id, row -> row_id, rc );
    } else {
        dst -> data = &( row -> quality . data[ read_start ] );
        dst -> len  = read_len;
    }
    return rc;
}

static rc_t copy_loop( p_reader_t reader,
                       p_writer_t writer,
                       p_disposition_counts_t counts ) {
    row_range_t row_range;
    u8_slice_t sliced_qual;
    row_t row;
    uint64_t n = 0;

    rc_t rc = allocate_slice( &( row . computed_read_filter ), 32 );
    if ( 0 != rc ) { return rc; }
    rc = reader_range( reader, 0, &row_range );
    if ( 0 != rc ) { return rc; }

    row . row_id = row_range .start;
    while ( 0 == rc && n < row_range . count ) {
        rc = read_row( reader, &row );
        if ( 0 == rc ) {
            rc = check_equal_len( &row );
        }
        if ( 0 == rc ) {
            rc = reallocate_slice( &( row . computed_read_filter ), row . read_filter . len * 2 );
        }
        for ( uint32_t read_id = 0; 0 == rc && read_id < row . read_filter . len; ++read_id ) {
            uint8_t filter = row . read_filter . data[ read_id ];
            if ( ( row . read_type . data[ read_id ] & SRA_READ_TYPE_BIOLOGICAL ) == SRA_READ_TYPE_BIOLOGICAL ) {
                ReadStatus status = original_filter;
                rc = slice_quality( &row, read_id, &sliced_qual );
                if ( 0 == rc ) {
                    if ( filter == SRA_READ_FILTER_PASS ) {
                        status = calculate_read_status( &sliced_qual );
                        if ( status != keep ) {
                            filter = SRA_READ_FILTER_REJECT;
                            counts -> total_changes ++;
                        }
                    }
                    updateCounts( status, row . read_len . data [ read_id ], counts );
                }
            }
            row . computed_read_filter . data[ read_id ] = filter;
        }

        if ( 0 == rc ) {
            row . computed_read_filter . len = row . read_filter . len;
            rc = write_row( writer, &row );
        }

        if ( 0 == rc ) {
            n++;
            row . row_id++;
        }
    }
    deallocate_slice( &( row . computed_read_filter ) );
    return rc;
}

/* copy the QUALITY and READ_FILTER column from src to dst,
 * and also calculate a new READ_FILTER column to be temporarily writen to dst_*/
static rc_t copy_quality_and_filter( VDBManager * mgr,
                                     const char * src,
                                     const char * dst,
                                     p_disposition_counts_t counts ) {
    p_reader_t reader;
    rc_t rc = make_reader( &reader, mgr, src, 5, "QUALITY", "READ_FILTER", "READ_START", "READ_LEN", "READ_TYPE" );
    if ( 0 == rc ) {
        p_writer_t writer;
        rc = make_writer( &writer, mgr, dst, 3, "QUALITY_CACHE", "READ_FILTER_CACHE", "TMP_FILTER" );
        if ( 0 == rc ) {
            rc = copy_loop( reader, writer, counts );
            destroy_writer( writer );
        }
        destroy_reader( reader );
    }
    return rc;
}

static rc_t rewrite_filter( VDBManager * mgr, const char * src, const char * dst ) {
    p_reader_t reader;
    p_writer_t writer;
    rc_t rc = make_reader( &reader, mgr, src, 1, "TMP_FILTER" );
    if ( 0 != rc ) { return rc; }
    rc = make_rewriter( &writer, mgr, dst, 1, "READ_FILTER" );
    if ( 0 == rc ) {
        row_range_t row_range;
        rc = reader_range( reader, 0, &row_range );
        if ( 0 == rc ) {
            u8_slice_t read_filter;
            int64_t row_id = row_range .start;
            uint64_t n = 0;
            while ( 0 == rc && n < row_range . count ) {
                rc = reader_get_u8( reader, 0, row_id, &read_filter );
                if ( 0 == rc ) {
                    rc = writer_open_row( writer, row_id );
                }
                if ( 0 == rc ) {
                    rc = writer_writeu8( writer, row_id, 0, &read_filter );
                }
                if ( 0 == rc ) {
                    rc = writer_close_row( writer, row_id );
                }
                if ( 0 == rc ) {
                    row_id++;
                    n++;
                }
            }
        }
        destroy_writer( writer );
    }
    destroy_reader( reader );
    return rc;
}

rc_t perform_split( VDBManager * mgr, const char * src, const char * dst ) {
    disposition_counts_t counts;
    clearCounts( &counts );
    rc_t rc = copy_quality_and_filter( mgr, src, dst, &counts );
    if ( 0 == rc ) {
        /* remove QUALITY from src - to 'delight' it */
        rc = remove_column( mgr, src, "QUALITY", "ORIGINAL_QUALITY" );
    }
    if ( 0 == rc && ( counts . total_changes > 0 ) ) {
        /* re-write the READ_FILTER column in the source-accession from DST.TMP_FILTER */
        rc = rewrite_filter( mgr, dst, src );   /* !!! src and dst switched on purpose */
    }
    if ( 0 == rc ) {
        /* remove TMP_FILTER from dst - it is not needed any more */
        rc = remove_column( mgr, dst, "TMP_FILTER", "" );
    }
    if ( 0 == rc ) {
        /* enter the tool usage into the HISTORY node of the table-metadata */
        rc = enter_history_entry( mgr, src, &counts );
    }
    return rc;
}

/***************************************************************************/

static void print_slice( const char * name, p_u8_slice_t slice ) {
    KOutMsg( "%s[%u]:", name, slice -> len );
    for ( uint32_t i = 0; i < slice -> len; ++i ) {
        KOutMsg( "0x%02X|%02u-", slice -> data[ i ], slice -> data[ i ] );
    }
    KOutMsg( "\n" );
}

static rc_t test_loop( p_reader_t reader ) {
    row_range_t row_range;
    uint64_t n = 0;
    int64_t row_id;
    u8_slice_t qual;

    rc_t rc = reader_range( reader, 0, &row_range );
    if ( 0 != rc ) { return rc; }
    row_id = row_range .start;
    while ( 0 == rc && n < 10 ) {
        rc = reader_get_u8( reader, 0, row_id, &qual );
        print_slice( "Q", &qual );
        if ( 0 == rc ) {
            n++;
            row_id++;
        }
    }
    return rc;
}

rc_t perform_test( VDBManager * mgr, const char * src, const char * dst ) {
    p_reader_t reader;
    rc_t rc = make_reader( &reader, mgr, src, 1, "QUALITY" );
    if ( 0 == rc ) {
        rc = test_loop( reader );
        destroy_reader( reader );
    }
    return rc;
}

