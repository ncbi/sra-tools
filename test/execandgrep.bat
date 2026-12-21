@echo off
REM ===========================================================================
REM
REM                            PUBLIC DOMAIN NOTICE
REM               National Center for Biotechnology Information
REM
REM  This software/database is a "United States Government Work" under the
REM  terms of the United States Copyright Act.  It was written as part of
REM  the author's official duties as a United States Government employee and
REM  thus cannot be copyrighted.  This software/database is freely available
REM  to the public for use. The National Library of Medicine and the U.S.
REM  Government have not placed any restriction on its use or reproduction.
REM
REM  Although all reasonable efforts have been taken to ensure the accuracy
REM  and reliability of the software and data, the NLM and the U.S.
REM  Government do not and cannot warrant the performance or results that
REM  may be obtained by using this software or data. The NLM and the U.S.
REM  Government disclaim all warranties, express or implied, including
REM  warranties of performance, merchantability or fitness for any particular
REM  purpose.
REM
REM  Please cite the author in any work or product based on this material.
REM
REM ===========================================================================

REM
REM A helper script to grep output of a command line
REM (useful in CMake which does not do redirections on its own)
REM
REM %1 - the command line
REM %2 - pattern to grep for
REM
REM return code: as returned by command | findstr

setlocal

set "CMD=%~1"
set "CMD=%CMD:/=\%"
set "PATTERN=%~2"

for /f "tokens=1" %%A in ("%CMD%") do set "EXE=%%A"

if not exist %EXE% (
    echo %EXE% does not exist. Skipping the test.
    exit /b 0
)

shift
shift

%CMD% 2>&1 | findstr /C:"%PATTERN%" >nul

exit /b %ERRORLEVEL%
