# ===========================================================================
#
#                            PUBLIC DOMAIN NOTICE
#               National Center for Biotechnology Information
#
#  This software/database is a "United States Government Work" under the
#  terms of the United States Copyright Act.  It was written as part of
#  the author's official duties as a United States Government employee and
#  thus cannot be copyrighted.  This software/database is freely available
#  to the public for use. The National Library of Medicine and the U.S.
#  Government have not placed any restriction on its use or reproduction.
#
#  Although all reasonable efforts have been taken to ensure the accuracy
#  and reliability of the software and data, the NLM and the U.S.
#  Government do not and cannot warrant the performance or results that
#  may be obtained by using this software or data. The NLM and the U.S.
#  Government disclaim all warranties, express or implied, including
#  warranties of performance, merchantability or fitness for any particular
#  purpose.
#
#  Please cite the author in any work or product based on this material.
#
# ===========================================================================

add_compile_definitions( __mod__="test/external/vdb-decrypt" )

if ( NOT WIN32 )
    ToolsRequired(vdb-decrypt vdb-encrypt)

	set ( VDB_DECRYPT  ${DIRTOTEST}/vdb-decrypt )
	set ( VDB_ENCRYPT  ${DIRTOTEST}/vdb-encrypt )

	TestHelpAndVersion( ${VDB_DECRYPT} )
	TestHelpAndVersion( ${VDB_ENCRYPT} )

	# other standard options
	add_test ( NAME Test_vdb_decrypt-Standard COMMAND ${EXECANDGREP} "${VDB_DECRYPT} -vvvv SRR000123" "Seeding the random number generator" )
	add_test ( NAME Test_vdb_encrypt-Standard COMMAND ${EXECANDGREP} "${VDB_ENCRYPT} -vvvv SRR000123" "Seeding the random number generator" )

    # non-0 exit code if called without arguments
    add_test( NAME Test_vdb_decrypt_Exit
        COMMAND sh "${DIRTOTEST}/vdb-decrypt >/dev/null"
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} )
    set_tests_properties(Test_vdb_decrypt_Exit PROPERTIES WILL_FAIL TRUE)
    add_test( NAME Test_vdb_encrypt_Exit
        COMMAND sh "${DIRTOTEST}/vdb-encrypt >/dev/null"
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} )
    set_tests_properties(Test_vdb_encrypt_Exit PROPERTIES WILL_FAIL TRUE)

else()
#TODO: make run on Windows
endif()
