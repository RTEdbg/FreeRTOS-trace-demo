@echo off
REM Transfer data from embedded system using J-Link Debug Probe GDB Server
"c:\RTEdbg\UTIL\RTEgetData\RTEgetData.exe" 2331 0x30000000 0 -p -decode=Decode.bat -filter=0xFFFFFFFF -priority -driver=JLinkGDBServerCL.exe -msgsize=65535 -clear -log=\1\_RTEgetData.log

