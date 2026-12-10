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

if ( NOT WIN32 )

	# libgeneral-writerx
	set( SRC
		general-writer.cpp
		utf8-like-int-codec.c
	)

	GenerateStaticLibs( general-writer "${SRC}" )

	# gw-dumper

	add_executable( gw-dumper gw-dumper.cpp )
	add_dependencies ( gw-dumper general-writer )
	target_link_libraries ( gw-dumper
		general-writer
		${COMMON_LIBS_READ}
	)

	if( RUN_SANITIZER_TESTS )
		add_executable( gw-dumper-asan gw-dumper.cpp )
		add_dependencies ( gw-dumper-asan general-writer-asan )
		target_link_libraries ( gw-dumper-asan
			general-writer-asan
			${COMMON_LIBS_READ}
		)
		target_compile_options( gw-dumper-asan PRIVATE -fsanitize=address )
		target_link_options( gw-dumper-asan PRIVATE -fsanitize=address )

		add_executable( gw-dumper-tsan gw-dumper.cpp )
		add_dependencies ( gw-dumper-tsan general-writer-tsan )
		target_link_libraries ( gw-dumper-tsan
			general-writer-tsan
			${COMMON_LIBS_READ}
		)
		target_compile_options( gw-dumper-tsan PRIVATE -fsanitize=thread )
		target_link_options( gw-dumper-tsan PRIVATE -fsanitize=thread )
	endif()

	if ( NOT TOOLS_ONLY )
		add_subdirectory( test )
	endif()

endif()
