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

#ifndef _h_writer_
#define _h_writer_

#include "slice.h"

#ifndef _h_vdb_manager_
#include <vdb/manager.h>
#endif

#ifndef _h_kfs_directory_
#include "kfs/directory.h"
#endif

#ifndef _h_kfs_file_
#include "kfs/file.h"
#endif

struct writer_t;
typedef struct writer_t* p_writer_t;

rc_t make_writer( p_writer_t *self, VDBManager * mgr, const char * dst, int n, ... );
rc_t make_rewriter( p_writer_t *self, VDBManager * mgr, const char * dst, int n, ... );
rc_t destroy_writer( p_writer_t self );
rc_t writer_open_row( p_writer_t self, int64_t row_id );
rc_t writer_writeu8( p_writer_t self, int64_t row_id, uint32_t idx, p_u8_slice_t data );
rc_t writer_close_row( p_writer_t self, int64_t row_id );

struct report_t;
typedef struct report_t* p_report_t;

rc_t make_report( p_report_t *self, KDirectory * dir, const char * path );
rc_t destroy_report( p_report_t self );
rc_t write_report( p_report_t self, const char * fmt, ... );

#endif
