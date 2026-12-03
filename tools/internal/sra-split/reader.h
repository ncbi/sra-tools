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

#include "kfc/defs.h"
#ifndef _h_vdb_manager_
#include <vdb/manager.h>
#endif

struct parallel_reader_t;
typedef struct parallel_reader_t* p_parallel_reader_t;

rc_t make_parallel_reader( p_parallel_reader_t *self, VDBManager * mgr, const char * src );
rc_t destroy_parallel_reader( p_parallel_reader_t self );
bool parallel_reader_done( p_parallel_reader_t self );
rc_t parallel_reader_get_quality( p_parallel_reader_t self, uint8_t ** data, uint32_t * len );
rc_t parallel_reader_get_filter( p_parallel_reader_t self, uint8_t ** data, uint32_t * len );
int64_t parallel_reader_get_row_id( p_parallel_reader_t self );
void parallel_reader_next( p_parallel_reader_t self );

/***************************************************************************/

struct serial_reader_t;
typedef struct serial_reader_t* p_serial_reader_t;

rc_t make_serial_reader( p_serial_reader_t *self, VDBManager * mgr, const char * src );
rc_t destroy_serial_reader( p_serial_reader_t self );

/***************************************************************************/

struct col_reader_t;
typedef struct col_reader_t* p_col_reader_t;

rc_t make_col_reader( p_col_reader_t * self, p_serial_reader_t sr, const char * column );
rc_t destroy_col_reader( p_col_reader_t self );
bool col_reader_done( p_col_reader_t self );
rc_t col_reader_get( p_col_reader_t self, uint8_t ** data, uint32_t * len );
int64_t col_reader_get_row_id( p_col_reader_t self );
void col_reader_next( p_col_reader_t self );


#endif
