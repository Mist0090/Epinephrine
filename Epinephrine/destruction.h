#pragma once
#include "Epinephrine.h"

typedef enum _SHUTDOWN_ACTION {
	ShutdownNoReboot,
	ShutdownReboot,
	ShutdownPowerOff
} SHUTDOWN_ACTION, *PSHUTDOWN_ACTION;

BOOL OverwriteBoot( void );
BOOL OverwriteBootAndSystem(void);
BOOL OverrideBoot( void );
BOOL BSOD( DWORD errorcode );
BOOL SetProcessCritical( void );
BOOL Poweroff( SHUTDOWN_ACTION shutdownOption );
DWORD WINAPI WipeAllDrivesThread( LPVOID param );
DWORD WINAPI WipeAllDrivesSysThread(LPVOID param);
