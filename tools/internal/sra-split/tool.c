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

#include "tool.h"

#ifndef _h_kfs_directory_
#include "kfs/directory.h"
#endif

#ifndef _h_vdb_manager_
#include "vdb/manager.h"
#endif

#include "splitter.h"
#include "err_msg.h"

typedef struct tool_t {
    VDBManager * mgr;
    const char * src;
    const char * dst;
} tool_t;

rc_t make_tool( p_tool_t * self, const char * src, const char * dst ) {
    rc_t rc = 0;
    p_tool_t o = calloc( 1, sizeof( tool_t ) );
    if ( NULL == o ) {
        rc = RC( rcExe, rcNoTarg, rcAllocating, rcMemory, rcExhausted );
    } else {
        KDirectory * dir;
        rc = KDirectoryNativeDir( &dir );
        if ( 0 != rc ) {
            ErrMsg( "KDirectoryNativeDir() -> %R", rc );
        } else {
            rc = VDBManagerMakeUpdate( &( o-> mgr ), dir );
            KDirectoryRelease( dir );
            if ( 0 != rc ) {
                ErrMsg( "VDBManagerMakeUpdate() -> %R", rc );
            } else {
                o -> src = src;
                o -> dst = dst;
            }
        }
    }
    if ( 0 == rc ) {
        *self = o;
    } else {
        *self = NULL;
        destroy_tool( o );
    }
    return rc;
}

rc_t run_tool( p_tool_t self, bool serial ) {
    rc_t rc = 0;
    if ( serial ) {
        rc = split_serial( self -> mgr, self -> src, self -> dst );
    } else {
        rc = split_parallel( self -> mgr, self -> src, self -> dst );
    }
    if ( 0 == rc ) {
        rc = remove_column( self -> mgr, self -> src, "QUALITY", "ORIGINAL_QUALITY" );
    }
    if ( 0 == rc ) {
        rc = enter_history_entry( self -> mgr, self -> src );
    }
    return rc;
}

rc_t destroy_tool( p_tool_t self ) {
    rc_t rc = 0;
    if ( NULL != self ) {
        VDBManagerRelease( self -> mgr );
        free( self );
    }
    return rc;
}
