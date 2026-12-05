@echo off
setlocal
if "%~1"=="" (
 echo Usage: start_grammar.bat "C:\path\to\LanguageTool" [port]
 exit /b 1
)
set "LT=%~1"
set "PORT=%~2"
if not defined PORT set "PORT=8081"
if not exist "%LT%\languagetool-server.jar" (
 echo Missing languagetool-server.jar. Extract the official LanguageTool standalone distribution first.
 exit /b 1
)
where java >nul 2>nul || (echo Java runtime is required. & exit /b 1)
pushd "%LT%" || exit /b 1
rem Default server is loopback-only. Do not use --public.
java -cp languagetool-server.jar org.languagetool.server.HTTPServer --port %PORT%
set "RC=%ERRORLEVEL%"
popd
exit /b %RC%
