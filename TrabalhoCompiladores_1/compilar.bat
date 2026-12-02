@echo off
REM ===========================================================================
REM Gera o analisador sintatico com o yacc (bison), o analisador lexico com o
REM lex (flex) e compila o compilador completo da linguagem Pakao.
REM ===========================================================================
setlocal

REM O bison chama o m4 passando o caminho dos arquivos de apoio sem aspas, o que
REM falha quando ele contem espacos ("C:\Flex Windows"). A conversao para o
REM formato curto 8.3 (%%~sI) resolve o problema.
for %%I in ("C:\Flex Windows\bison\share\bison") do set "BISON_PKGDATADIR=%%~sI"

echo [1/3] yacc  : gerando trab_1.tab.c e trab_1.tab.h ...
bison -d -v trab_1.y
if errorlevel 1 goto erro

echo [2/3] lex   : gerando lex.yy.c ...
flex trab_1.l
if errorlevel 1 goto erro

echo [3/3] gcc   : gerando a.exe ...
gcc -o a.exe main.c trab_1.tab.c lex.yy.c arvore.c tabela_simbolos.c semantica.c
if errorlevel 1 goto erro

echo.
echo Compilacao concluida com sucesso. Execute com: a.exe
goto fim

:erro
echo.
echo FALHA na compilacao.

:fim
endlocal
