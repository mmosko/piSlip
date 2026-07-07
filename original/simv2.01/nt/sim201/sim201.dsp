# Microsoft Developer Studio Project File - Name="sim201" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Console Application" 0x0103

CFG=sim201 - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "sim201.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "sim201.mak" CFG="sim201 - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "sim201 - Win32 Release" (based on "Win32 (x86) Console Application")
!MESSAGE "sim201 - Win32 Debug" (based on "Win32 (x86) Console Application")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "sim201 - Win32 Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "Release"
# PROP Intermediate_Dir "Release"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_CONSOLE" /D "_MBCS" /YX /FD /c
# ADD CPP /nologo /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_CONSOLE" /D "_MBCS" /YX /FD /c
# ADD BASE RSC /l 0x409 /d "NDEBUG"
# ADD RSC /l 0x409 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /subsystem:console /machine:I386
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /subsystem:console /machine:I386

!ELSEIF  "$(CFG)" == "sim201 - Win32 Debug"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Debug"
# PROP BASE Intermediate_Dir "Debug"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug"
# PROP Intermediate_Dir "Debug"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_CONSOLE" /D "_MBCS" /YX /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I "..\FABRICS" /I "..\INPUTACTIONS" /I "..\TRAFFIC" /I "..\ALGORITHMS" /I "..\OUTPUTACTIONS" /I "..\\" /D "WIN32" /D "_DEBUG" /D "_CONSOLE" /D "_MBCS" /D "LIST_MINMAX" /D "LIST_HISTOGRAM" /YX /FD /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /subsystem:console /debug /machine:I386 /pdbtype:sept
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /subsystem:console /debug /machine:I386 /pdbtype:sept

!ENDIF 

# Begin Target

# Name "sim201 - Win32 Release"
# Name "sim201 - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Group "Algo"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\algorithms\ap2driver.c
# End Source File
# Begin Source File

SOURCE=..\algorithms\assign2sap.c
# End Source File
# Begin Source File

SOURCE=..\algorithms\fifo.c
# End Source File
# Begin Source File

SOURCE=..\algorithms\maxsize.c
# End Source File
# Begin Source File

SOURCE=..\algorithms\mcast_random.c
# End Source File
# Begin Source File

SOURCE=..\algorithms\miscfns.c
# End Source File
# Begin Source File

SOURCE=..\algorithms\nullschedulingalgorithm.c
# End Source File
# Begin Source File

SOURCE=..\algorithms\pim.c
# End Source File
# Begin Source File

SOURCE=..\algorithms\pri_combo.c
# End Source File
# Begin Source File

SOURCE=..\algorithms\pri_fifo.c
# End Source File
# Begin Source File

SOURCE=..\algorithms\pri_mcast_random.c
# End Source File
# Begin Source File

SOURCE=..\algorithms\pri_slip_prime.c
# End Source File
# Begin Source File

SOURCE=..\algorithms\schedulestats.c
# End Source File
# Begin Source File

SOURCE=..\algorithms\slip_pkt.c
# End Source File
# Begin Source File

SOURCE=..\algorithms\slip_prime.c
# End Source File
# Begin Source File

SOURCE=..\stat.c
# End Source File
# End Group
# Begin Group "Outputs"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\outputactions\defaultoutputaction.c
# End Source File
# Begin Source File

SOURCE=..\outputactions\packetoutputaction.c
# End Source File
# Begin Source File

SOURCE=..\outputactions\strictpriorityoutputaction.c
# End Source File
# End Group
# Begin Group "Fabric"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\fabrics\crossbar.c
# End Source File
# Begin Source File

SOURCE=..\fabrics\output.c
# End Source File
# End Group
# Begin Group "Traffic"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\traffic\bernoulli_iid_nonuniform.c
# End Source File
# Begin Source File

SOURCE=..\traffic\bernoulli_iid_uniform.c
# End Source File
# Begin Source File

SOURCE=..\traffic\bursty.c
# End Source File
# Begin Source File

SOURCE=..\traffic\keepfull.c
# End Source File
# Begin Source File

SOURCE=..\traffic\packet.c
# End Source File
# Begin Source File

SOURCE=..\traffic\periodictrace.c
# End Source File
# Begin Source File

SOURCE=..\traffic\trace.c
# End Source File
# Begin Source File

SOURCE=..\traffic\tracepacket.c
# End Source File
# Begin Source File

SOURCE=..\traffic\tracepacketremote.c
# End Source File
# Begin Source File

SOURCE=..\traffic\vcpacket.c
# End Source File
# End Group
# Begin Group "Inputs"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\inputactions\defaultinputaction.c
# End Source File
# Begin Source File

SOURCE=..\inputactions\utils.c
# End Source File
# End Group
# Begin Source File

SOURCE=..\bitmap.c
# End Source File
# Begin Source File

SOURCE=..\cell.c
# End Source File
# Begin Source File

SOURCE=..\circbuffer.c
# End Source File
# Begin Source File

SOURCE=..\create.c
# End Source File
# Begin Source File

SOURCE=..\debug.c
# End Source File
# Begin Source File

SOURCE=..\histogram.c
# End Source File
# Begin Source File

SOURCE=..\latencystats.c
# End Source File
# Begin Source File

SOURCE=..\lists.c
# End Source File
# Begin Source File

SOURCE=..\sim.c
# End Source File
# Begin Source File

SOURCE=..\switchstats.c
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=..\algorithms\algorithm.h
# End Source File
# Begin Source File

SOURCE=..\algorithms\algorithmtable.h
# End Source File
# Begin Source File

SOURCE=..\algorithms\assign2.h
# End Source File
# Begin Source File

SOURCE=..\bitmap.h
# End Source File
# Begin Source File

SOURCE=..\circbuffer.h
# End Source File
# Begin Source File

SOURCE=..\histogram.h
# End Source File
# Begin Source File

SOURCE=..\latencystats.h
# End Source File
# Begin Source File

SOURCE=..\lists.h
# End Source File
# Begin Source File

SOURCE=..\algorithms\miscfns.h
# End Source File
# Begin Source File

SOURCE=..\algorithms\pim.h
# End Source File
# Begin Source File

SOURCE=..\algorithms\pri_rr.h
# End Source File
# Begin Source File

SOURCE=..\algorithms\rr.h
# End Source File
# Begin Source File

SOURCE=..\algorithms\schedulestats.h
# End Source File
# Begin Source File

SOURCE=..\sim.h
# End Source File
# Begin Source File

SOURCE=..\stat.h
# End Source File
# Begin Source File

SOURCE=..\switchstats.h
# End Source File
# Begin Source File

SOURCE=..\types.h
# End Source File
# End Group
# Begin Group "Resource Files"

# PROP Default_Filter "ico;cur;bmp;dlg;rc2;rct;bin;rgs;gif;jpg;jpeg;jpe"
# End Group
# End Target
# End Project
