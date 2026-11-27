@echo off
setlocal EnableExtensions
chcp 65001 >nul
set "DEST=G:\Projetos\TV_AV_ENTREGA_GITHUB"
set "SRC=C:\Projetos\TV_SimulIDE\SimuliDE_110-main\SimuliDE_110-main"
set "SIM=C:\Users\cleyton\Documents\Trabalhos 10 Periodo da UEMG\Trabalho_Pratico_Grupo_10_Cleyton_UEMG\Trabalho_Pratico_Grupo_10_Cleyton_UEMG\TV.sim1"
set "FIRMBASE=G:\Projeto_Simulide"
echo.
echo ===== TV_AV - PREPARACAO DE ENTREGA =====
echo Destino: %DEST%
echo.
if not exist "%SRC%\SimulIDE.pro" (
  echo [ERRO] Fonte SimulIDE nao encontrada em:
  echo %SRC%
  echo Verifique a pasta real antes de continuar.
  goto :fim
)
if not exist "%SIM%" (
  echo [AVISO] Circuito TV.sim1 nao encontrado na pasta informada.
)
if not exist "%DEST%" mkdir "%DEST%"
for %%D in (componentes integracao firmware circuitos evidencias) do if not exist "%DEST%\%%D" mkdir "%DEST%\%%D"
echo.
echo [1] Copiando componentes reais...
for %%F in (tvav.cpp tvav.h tvav8.cpp tvav8.h) do (
  if exist "%SRC%\src\gui\circuitwidget\components\outputs\displays\%%F" (
    copy /Y "%SRC%\src\gui\circuitwidget\components\outputs\displays\%%F" "%DEST%\componentes\" >nul
    echo   OK %%F
  ) else (
    echo   [FALTOU] %%F
  )
)
echo.
echo [2] Copiando arquivos de integracao...
for %%F in (itemlibrary.cpp) do (
  if exist "%SRC%\src\gui\circuitwidget\%%F" copy /Y "%SRC%\src\gui\circuitwidget\%%F" "%DEST%\integracao\" >nul
)
copy /Y "%SRC%\SimulIDE.pro" "%DEST%\integracao\" >nul
echo.
echo [3] Copiando circuito salvo...
if exist "%SIM%" (
  copy /Y "%SIM%" "%DEST%\circuitos\TV.sim1" >nul
  echo   OK TV.sim1
) else echo   [FALTOU] TV.sim1
echo.
echo [4] Localizando firmware V8.1 no HD externo...
if not exist "%DEST%\firmware\V8_1_validado" mkdir "%DEST%\firmware\V8_1_validado"
if exist "%FIRMBASE%\TV_AV_V8_1_interativa" (
  for /R "%FIRMBASE%\TV_AV_V8_1_interativa" %%F in (*.c *.h *.hex) do (
    copy /Y "%%~fF" "%DEST%\firmware\V8_1_validado\%%~nxF" >nul
    echo   Copiado %%~nxF
  )
) else (
  echo   Pasta V8_1_interativa nao encontrada.
)
if exist "%FIRMBASE%\TV_AV_V8_1_menu_desenho_animacao_xadrez.zip" (
  copy /Y "%FIRMBASE%\TV_AV_V8_1_menu_desenho_animacao_xadrez.zip" "%DEST%\firmware\" >nul
  echo   Pacote original V8.1 preservado.
)
if exist "%FIRMBASE%\TV_AV_V8_2_firmware_completo.zip" (
  if not exist "%DEST%\firmware\experimental" mkdir "%DEST%\firmware\experimental"
  copy /Y "%FIRMBASE%\TV_AV_V8_2_firmware_completo.zip" "%DEST%\firmware\experimental\" >nul
  echo   V8.2 copiada como experimental, sem substituir V8.1.
)
echo.
echo [5] Relatorio dos arquivos existentes...
(
 echo TV_AV - INVENTARIO DA ENTREGA
 echo Pasta: %DEST%
 echo.
 echo COMPONENTES:
 dir /b "%DEST%\componentes" 2^>nul
 echo.
 echo INTEGRACAO:
 dir /b "%DEST%\integracao" 2^>nul
 echo.
 echo FIRMWARE:
 dir /s /b "%DEST%\firmware\*.c" 2^>nul
 dir /s /b "%DEST%\firmware\*.hex" 2^>nul
 echo.
 echo CIRCUITOS:
 dir /b "%DEST%\circuitos" 2^>nul
) > "%DEST%\INVENTARIO_ENTREGA.txt"
echo.
echo ===== CONCLUIDO: COPIA LOCAL =====
echo Verifique INVENTARIO_ENTREGA.txt e README.md antes de publicar.
echo IMPORTANTE: conferir se o .sim1 aponta ao firmware HEX correto.
echo.
dir /b "%DEST%\componentes"
echo.
dir /b "%DEST%\circuitos"
:fim
endlocal
pause
