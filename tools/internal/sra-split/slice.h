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

#ifndef _h_slice_
#define _h_slice_

#include <stdint.h>

typedef struct u8_slice_t {
    uint8_t * data;
    uint32_t len;
    uint32_t allocated;
} u8_slice_t;
typedef struct u8_slice_t* p_u8_slice_t;

typedef struct u32_slice_t {
    uint32_t * data;
    uint32_t len;
} u32_slice_t;
typedef struct u32_slice_t* p_u32_slice_t;

typedef struct row_range_t {
    int64_t start;
    uint64_t count;
} row_range_t;
typedef struct row_range_t* p_row_range_t;

typedef struct disposition_counts_t {
    uint64_t Count[ 6 ];
    uint64_t BaseCount[ 6 ];
    uint64_t total_changes;
} disposition_counts_t;
typedef struct disposition_counts_t* p_disposition_counts_t;


#endif
