@echo off
REM Transfer data from embedded system using ST-Link Debug Probe GDB Server
"c:\RTEdbg\UTIL\RTEgetData\RTEgetData.exe" 61234 0x30000000 0 -p -decode=Decode.bat -priority -driver=stlinkserver.exe -driver="ST-LINK_gdbserver.exe" -clear
