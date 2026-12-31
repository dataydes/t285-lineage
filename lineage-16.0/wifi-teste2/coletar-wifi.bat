@echo off
rem Coleta registros do Wi-Fi do SM-T285. Nao altera o sistema; so liga o registro detalhado.
cd /d "%~dp0"
if not exist adb.exe (
  echo Coloque este arquivo dentro da pasta platform-tools, junto do adb.exe.
  pause
  exit /b 1
)
set OUT=wifi-logs
if not exist %OUT% mkdir %OUT%
echo Conecte o tablet pelo USB e aceite a autorizacao na tela dele.
adb wait-for-device
adb root
ping -n 4 127.0.0.1 >nul
adb wait-for-device
adb shell id > %OUT%\id.txt 2>&1
findstr /c:"uid=0" %OUT%\id.txt >nul
if errorlevel 1 (
  echo.
  echo Sem acesso root pelo ADB. No tablet: Opcoes do desenvolvedor, Acesso root, Somente ADB.
  echo Depois feche esta janela e rode o arquivo de novo. Se a opcao nao existir, aperte uma tecla para seguir.
  pause
)
adb logcat -G 8M
adb shell settings put global wifi_verbose_logging_enabled 1
echo Reiniciando o Wi-Fi do tablet...
adb shell svc wifi disable
ping -n 6 127.0.0.1 >nul
adb shell svc wifi enable
ping -n 11 127.0.0.1 >nul
adb shell /vendor/bin/wpa_cli -p /data/misc/wifi/sockets -i wlan0 log_level DEBUG > %OUT%\wpa_nivel.txt 2>&1
adb logcat -b all -c
echo.
echo AGORA: no tablet, toque na sua rede e tente conectar.
echo Espere 1 minuto em "Conectando" e so depois aperte uma tecla aqui.
pause
echo Salvando...
adb logcat -b all -d -v threadtime > %OUT%\log.txt 2>&1
adb shell dmesg > %OUT%\kernel.txt 2>&1
adb shell dumpsys wifi > %OUT%\wifi.txt 2>&1
adb shell dumpsys connectivity > %OUT%\conectividade.txt 2>&1
adb shell /vendor/bin/wpa_cli -p /data/misc/wifi/sockets -i wlan0 status > %OUT%\wpa_status.txt 2>&1
adb shell "ip addr; ip rule; ip route show table all; ls -la /data/misc/wifi /efs/wifi; getprop" > %OUT%\rede.txt 2>&1
adb shell settings put global wifi_verbose_logging_enabled 0
powershell -NoProfile -Command "Compress-Archive -Path '%OUT%\*' -DestinationPath 'wifi-logs.zip' -Force"
echo.
echo Pronto. Envie o arquivo wifi-logs.zip que esta nesta pasta.
pause
