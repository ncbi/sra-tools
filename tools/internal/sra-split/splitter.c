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
#include "reader.h"
#include "writer.h"
#include "err_msg.h"

#ifndef _h_kfs_directory_
#include "kfs/directory.h"
#endif

typedef struct parallel_splitter_t {
    KDirectory * dir;
    VDBManager * mgr;
    p_parallel_reader_t reader;
    p_parallel_writer_t writer;

} parallel_splitter_t;
typedef struct parallel_splitter_t* p_parallel_splitter_t;

static rc_t parallel_splitter_init( p_parallel_splitter_t *splitter, const char * src, const char * dst ){
    rc_t rc = 0;
    p_parallel_splitter_t o = NULL;
    o = calloc( 1, sizeof( parallel_splitter_t ) );
    if ( NULL == o ) {
        rc = RC( rcExe, rcNoTarg, rcAllocating, rcMemory, rcExhausted );
    } else {
        rc = KDirectoryNativeDir( &( o -> dir ) );
        if ( 0 != rc ) {
            ErrMsg( "KDirectoryNativeDir() -> %R", rc );
        } else {
            rc = VDBManagerMakeUpdate( &( o-> mgr ), o -> dir );
            if ( 0 != rc ) {
                ErrMsg( "VDBManagerMakeUpdate() -> %R", rc );
            } else {
                rc = parallel_reader_init( &( o -> reader ), o -> mgr, src );
                if ( 0 == rc ) {
                    rc = parallel_writer_init( &( o -> writer ), o -> mgr, dst );
                }
            }
        }
    }
    if ( 0 == rc ) {
        *splitter = o;
    } else {
       *splitter = NULL;
        if ( NULL != o ) {
            parallel_writer_destroy( o -> writer );
            parallel_reader_destroy( o -> reader );
            VDBManagerRelease( o -> mgr );
            KDirectoryRelease( o -> dir );
            free( o );
        }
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
                rc = parallel_writer_write( splitter -> writer, row_id, quality, quality_len, filter, filter_len );
                if ( 0 == rc ) {
                    parallel_reader_next( splitter -> reader );
                }
            }
        }
    }
    return rc;
}

static rc_t parallel_splitter_destroy( p_parallel_splitter_t splitter ){
    rc_t rc = 0;
    if ( NULL != splitter ) {
        parallel_writer_destroy( splitter -> writer );
        parallel_reader_destroy( splitter -> reader );
        VDBManagerRelease( splitter -> mgr );
        KDirectoryRelease( splitter -> dir );
        free( splitter );
    }
    return rc;
}

rc_t split_parallel( const char * src, const char * dst ) {
    p_parallel_splitter_t splitter;
    rc_t rc = parallel_splitter_init( &splitter, src, dst );
    if ( 0 == rc ) {
        rc = parallel_splitter_run( splitter );
        parallel_splitter_destroy( splitter );
    }
    return rc;
}

/***************************************************************************/

typedef struct serial_splitter_t {
    KDirectory * dir;
    VDBManager * mgr;
    p_serial_reader_t reader;
    p_serial_writer_t writer;

} serial_splitter_t;
typedef struct serial_splitter_t* p_serial_splitter_t;

static rc_t serial_splitter_destroy( p_serial_splitter_t splitter ){
    rc_t rc = 0;
    if ( NULL != splitter ) {
        serial_writer_destroy( splitter -> writer );
        serial_reader_destroy( splitter -> reader );
        VDBManagerRelease( splitter -> mgr );
        KDirectoryRelease( splitter -> dir );
        free( splitter );
    }
    return rc;
}

static rc_t serial_splitter_init( p_serial_splitter_t *splitter, const char * src, const char * dst ){
    rc_t rc = 0;
    p_serial_splitter_t o = NULL;
    o = calloc( 1, sizeof( serial_splitter_t ) );
    if ( NULL == o ) {
        rc = RC( rcExe, rcNoTarg, rcAllocating, rcMemory, rcExhausted );
    } else {
        rc = KDirectoryNativeDir( &( o -> dir ) );
        if ( 0 != rc ) {
            ErrMsg( "KDirectoryNativeDir() -> %R", rc );
        } else {
            rc = VDBManagerMakeUpdate( &( o-> mgr ), o -> dir );
            if ( 0 != rc ) {
                ErrMsg( "VDBManagerMakeUpdate() -> %R", rc );
            } else {
                rc = serial_reader_init( &( o -> reader ), o -> mgr, src );
                if ( 0 == rc ) {
                    rc = serial_writer_init( &( o -> writer ), o -> mgr, dst );
                }
            }
        }
    }
    if ( 0 == rc ) {
        *splitter = o;
    } else {
        *splitter = NULL;
        serial_splitter_destroy( o );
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
            rc = col_writer_write( writer, row_id, data, len );
            if ( 0 == rc ) {
                col_reader_next( reader );
            }
        }
    }
    return rc;
}

static rc_t copy_column( p_serial_splitter_t splitter, const char * src, const char * dst ) {
    p_col_reader_t col_reader;
    rc_t rc = col_reader_init( &col_reader, splitter -> reader, src );
    if ( 0 == rc ) {
        p_col_writer_t col_writer;
        rc = col_writer_init( &col_writer, splitter -> writer, dst );
        if ( 0 == rc ) {
            rc = col_copy_loop( col_reader, col_writer );
            col_writer_destroy( col_writer );
        }
        col_reader_destroy( col_reader );
    }
    return rc;
}

rc_t split_serial( const char * src, const char * dst ) {
    p_serial_splitter_t splitter;
    rc_t rc = serial_splitter_init( &splitter, src, dst );
    if ( 0 == rc ) {
        rc = copy_column( splitter, "QUALITY", "QUALITY_CACHE" );
        if ( 0 == rc ) {
            rc = copy_column( splitter, "READ_FILTER", "READ_FILTER_CACHE" );
        }
        serial_splitter_destroy( splitter );
    }
    return rc;
}
