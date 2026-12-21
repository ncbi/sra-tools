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

add_compile_definitions( __mod__="test/external/vdb-config" )

if ( NOT WIN32 )

	ToolsRequired( vdb-config )
	set ( VDB_CONFIG  ${DIRTOTEST}/vdb-config )

	TestHelpAndVersion( ${VDB_CONFIG} )

	# other standard options
	add_test ( NAME Test_VdbConfig-Standard COMMAND ${EXECANDGREP} "${VDB_CONFIG} -+KFG SRR000123" "KFG: try to load from env. var" )

	GenerateExecutableWithDefs( test-vdb-config-model "test-vdb-config-model" "" "" "kapp;${COMMON_LINK_LIBRARIES};${COMMON_LIBS_READ}" )

	add_test( NAME Test_VDB_Config_model
		COMMAND model.sh ${TESTBINDIR}/test-vdb-config-model
		WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} )

	add_test( NAME Test_VDB_Config
		COMMAND test-vdb-config.sh "${DIRTOTEST}"
		WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} )

endif()