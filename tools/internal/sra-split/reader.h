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

#ifndef _h_reader_
#define _h_reader_

#include "slice.h"

#ifndef _h_vdb_manager_
#include <vdb/manager.h>
#endif

#ifndef _h_vdb_table_
#include <vdb/table.h>
#endif

struct reader_t;
typedef struct reader_t* p_reader_t;

rc_t make_reader( p_reader_t * self, VDBManager * mgr, const char * src, int col_count, ... );
rc_t destroy_reader( const p_reader_t self );
rc_t reader_range( p_reader_t self, uint32_t col_idx, p_row_range_t range );
rc_t reader_get_u8( const p_reader_t self, uint32_t col_idx, int64_t row_id, p_u8_slice_t slice );
rc_t reader_get_u32( const p_reader_t self, uint32_t col_idx, int64_t row_id, p_u32_slice_t slice );

#endif
