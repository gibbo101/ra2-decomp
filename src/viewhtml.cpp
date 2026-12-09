// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include <windows.h>
#include <stdio.h>
#include <string.h>

// FUNCTION: GAMEMD 0x00551630
bool ViewHTML(char const * name)
{
	char windir[MAX_PATH];
	char tempfile[MAX_PATH];
	char exename[MAX_PATH];
	char command[MAX_PATH];
	STARTUPINFO startup;
	PROCESS_INFORMATION process;
	DWORD written;

	if (name && strlen(name)) {
		GetWindowsDirectory(windir, MAX_PATH);
		GetTempFileName(windir, "WWS", 0, tempfile);
		strcpy(strrchr(tempfile, '.'), ".html");

		HANDLE file = CreateFile(tempfile, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
		if (file != INVALID_HANDLE_VALUE) {
			WriteFile(file, "<title>ViewHTML</title>", strlen("<title>ViewHTML</title>"), &written, NULL);
			CloseHandle(file);

			int result = (int)FindExecutable(tempfile, NULL, exename);
			DeleteFile(tempfile);
			if (result > 32) {
				sprintf(command, "[open] %s", name);
				memset(&startup, 0, sizeof(startup));
				startup.cb = sizeof(startup);
				return CreateProcess(exename, command, NULL, NULL, FALSE, 0, NULL, NULL, &startup, &process) == TRUE;
			}
		}
	}
	return false;
}
