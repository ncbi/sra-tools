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

#ifndef _h_vdb_manager_
#include <vdb/manager.h>
#endif

struct parallel_writer_t;
typedef struct parallel_writer_t* p_parallel_writer_t;

rc_t make_parallel_writer( p_parallel_writer_t *self, VDBManager * mgr, const char * dst );
rc_t destroy_parallel_writer( p_parallel_writer_t self );

rc_t write_parallel_writer( p_parallel_writer_t self, int64_t row_id,
                   uint8_t * quality, uint32_t quality_len,
                   uint8_t * filter, uint32_t filter_len );

/***************************************************************************/

struct serial_writer_t;
typedef struct serial_writer_t* p_serial_writer_t;

rc_t make_serial_writer( p_serial_writer_t *self, VDBManager * mgr, const char * dst );
rc_t destroy_serial_writer( p_serial_writer_t self );

/***************************************************************************/

struct col_writer_t;
typedef struct col_writer_t* p_col_writer_t;

rc_t make_col_writer( p_col_writer_t *self, p_serial_writer_t sw, const char * column );
rc_t destroy_col_writer( p_col_writer_t self );
rc_t write_col_writer( p_col_writer_t self, int64_t row_id, uint8_t * data, uint32_t len );


#endif
