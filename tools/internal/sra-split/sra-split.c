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

#ifndef _h_klib_out_
#include <klib/out.h>
#endif

#ifndef _h_kfs_directory_
#include "kfs/directory.h"
#endif

#ifndef _h_vdb_manager_
#include "vdb/manager.h"
#endif

#include <kapp/main.h>

#include "err_msg.h"
#include "writer.h"
#include "splitter.h"

#define OPTION_SRC "src"
#define OPTION_DST "dst"
#define OPTION_REP "rep"
#define ALIAS_SRC "s"
#define ALIAS_DST "d"
#define ALIAS_REP "r"

static const char * src_usage[] = { "accession to copy from", NULL };
static const char * dst_usage[] = { "new database to copy into", NULL };
static const char * rep_usage[] = { "file to report activity into", NULL };

OptDef MyOptions[] = {
    { OPTION_SRC, ALIAS_SRC, NULL, src_usage, 1, true, true },
    { OPTION_DST, ALIAS_DST, NULL, dst_usage, 1, true, true },
    { OPTION_REP, ALIAS_REP, NULL, rep_usage, 1, true, false }
};

const char UsageDefaultName[] = "sra-split";

rc_t CC UsageSummary ( const char * progname ) {
    return KOutMsg (
        "Summary: Copies the columns Quality and Read-Filter into new database.\n"
        "\n"
        "Usage:\n"
        "  %s --src <src_path> --dst <dst_path> [--rep <report-file>]\n"
        "\n", progname );
}

rc_t CC Usage ( const Args * args ) {
    const char * progname = UsageDefaultName;
    const char * fullpath = UsageDefaultName;
    rc_t rc;

    if ( NULL == args ) {
        rc = RC (rcApp, rcArgv, rcAccessing, rcSelf, rcNull);
    } else {
        rc = ArgsProgram ( args, &fullpath, &progname );
    }
    if ( 0 != rc) {
        progname = fullpath = UsageDefaultName;
    }
    UsageSummary( progname );

    KOutMsg ( "Options:\n" );
    HelpOptionsStandard();

    KOutMsg ( "\n" );

    HelpVersion( fullpath, KAppVersion() );

    return rc;
}

static const char* get_str_option( const Args *args, const char *name ) {
    const char* res = NULL;
    uint32_t count;
    rc_t rc = ArgsOptionCount( args, name, &count );
    if ( ( 0 == rc )&&( count > 0 ) ) {
        rc = ArgsOptionValue( args, name, 0, (const void **)&res );
    }
    return res;
}

/***************************************************************************
 *    Main:
 ***************************************************************************/
MAIN_DECL( argc, argv )
{
    VDB_INITIALIZE( argc, argv, VDB_INIT_FAILED );

    Args * args;

    SetUsage( Usage );
    SetUsageSummary( UsageSummary );

    rc_t rc = ArgsMakeAndHandle ( &args, argc, argv, 1,
                                  MyOptions, sizeof MyOptions / sizeof ( OptDef ) );
    if ( 0 != rc ) {
        ErrMsg( "ArgsMakeAndHandle() -> %R", rc );
    } else {
        const char * src = get_str_option( args, OPTION_SRC );
        const char * dst = get_str_option( args, OPTION_DST );
        const char * rep = get_str_option( args, OPTION_REP );
        KDirectory * dir;
        rc_t rc = KDirectoryNativeDir( &dir );
        if ( 0 != rc ) {
            ErrMsg( "KDirectoryNativeDir() -> %R", rc );
        } else {
            p_report_t report = NULL;
            if ( NULL != rep ) {
                rc = make_report( &report, dir, rep );
            }
            VDBManager * mgr;
            rc = VDBManagerMakeUpdate( &mgr, dir );
            KDirectoryRelease( dir );
            if ( 0 != rc ) {
                ErrMsg( "VDBManagerMakeUpdate() -> %R", rc );
            } else {
                rc = perform_split( mgr, src, dst, report ); /* splitter.c */
            }
            VDBManagerRelease( mgr );
            if ( NULL != rep ) {
                destroy_report( report );
            }
        }
        ArgsWhack ( args );
    }
    return VDB_TERMINATE( rc );
}
