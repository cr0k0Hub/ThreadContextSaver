#include "utils.h"

BOOL doesProcessExist(DWORD PID) {
	HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION, FALSE, PID);
	if (hProcess == INVALID_HANDLE_VALUE || !hProcess) {
		wprintf(L"[-] failed to open process. Error: %ld\n", GetLastError());
		return FALSE;
	}
	wprintf(L"[0x%lp] process found\n", hProcess);

	CloseHandle(hProcess);
	return TRUE;
}
// THREAD_GET_CONTEXT 

const wchar_t* ThreadStateToString(ULONG state) {
	switch (state) {
	case 0:  return L"Initialized";
	case 1:  return L"Ready";
	case 2:  return L"Running";
	case 3:  return L"Standby";
	case 4:  return L"Terminated";
	case 5:  return L"Waiting";
	case 6:  return L"Transition";
	case 7:  return L"DeferredReady";
	default: return L"Unknown";
	}
}

int main() {
	DWORD	 PID         = 0;
	ULONG    uBufferSize = 0;
	NTSTATUS ntStatus    = 0;

	HMODULE hNtdllModule = GetModuleHandleW(L"ntdll.dll");
	if (hNtdllModule == NULL) {
		wprintf(L"[-] GetModuleHandleW failed. Error: %lu\n", GetLastError());
		return EXIT_FAILURE;
	}

	fn_NtQuerySystemInformation NtQuerySystemInformation = (fn_NtQuerySystemInformation)GetProcAddress(hNtdllModule, "NtQuerySystemInformation");
	if (!NtQuerySystemInformation) {
		wprintf(L"[-] failed to get NtQuerySystemInformation address\n");
		return EXIT_FAILURE;
	}

	ntStatus = NtQuerySystemInformation(SystemProcessInformation, NULL, 0, &uBufferSize);
	if (ntStatus != 0xC0000004) {
		wprintf(L"[-] NtQuerySystemInformation failed. Error: 0x%X\n", ntStatus);
		return EXIT_FAILURE;
	}
	wprintf(L"[!] returned buffer size: %lu\n", uBufferSize);

	PSYSTEM_PROCESS_INFORMATION procInfo = NULL;
	for (DWORD i = 0; i < 10; i++) {
		if (procInfo) {
			free(procInfo);
			procInfo = NULL;
		}

		uBufferSize += 1024 * 1024;
		procInfo = (PSYSTEM_PROCESS_INFORMATION)malloc(uBufferSize);
		if (!procInfo) {
			wprintf(L"[-] memory allocation failed. Error: %lu\n", GetLastError());
			return EXIT_FAILURE;
		}

		ntStatus = NtQuerySystemInformation(SystemProcessInformation, procInfo, uBufferSize, &uBufferSize);
		if (ntStatus == 0x00000000) {
			wprintf(L"[+] successfully retrieved process info. Current size: %lu\n", uBufferSize);
			break;
		}
		else if (ntStatus == 0xC0000004) {
			wprintf(L"[-] buffer too small. Increasing...\n");
			free(procInfo);
			continue;
		}
		else {
			wprintf(L"[-] NtQuerySystemInformation failed. Error: 0x%X\n", ntStatus);
			free(procInfo);
			return EXIT_FAILURE;
		}
	}

	wprintf(L"\nInput PID: ");
	scanf_s("%d", &PID);

	if (!doesProcessExist(PID)) {
		return EXIT_FAILURE;
	}

	PSYSTEM_PROCESS_INFORMATION currentProc = procInfo;
	while (currentProc) {
		if ((DWORD)currentProc->UniqueProcessId == PID) {
			wprintf(L"[+] found process in PSYSTEM_PROCESS_INFORMATION\n");
			break;
		}

		if (currentProc->NextEntryOffset == 0) {
			wprintf(L"[-] failed to found process in PSYSTEM_PROCESS_INFORMATION\n");
			return EXIT_FAILURE;
		}

		currentProc = (PSYSTEM_PROCESS_INFORMATION)((PBYTE)currentProc + currentProc->NextEntryOffset);
	}

	wprintf(L"\nImage name: %s\nCreate time: %lu\nNumber of threads: %lu\n",
		currentProc->ImageName.Buffer,
		currentProc->CreateTime,
		currentProc->NumberOfThreads
	);

	wprintf(L"\n"
		L"+---------------+------------------------+---------------------+----------+----------------------+----------------+\n"
		L"|   Client ID   |     Create Time        |    Kernel Time      | Priority |    Start Address     | Thread State   |\n"
		L"+---------------+------------------------+---------------------+----------+----------------------+----------------+\n");

	for (DWORD i = 0; i < currentProc->NumberOfThreads; i++) {
		PSYSTEM_THREAD_INFORMATION thread = &currentProc->Threads[i];

		ULONGLONG createTime = *((ULONGLONG*)&thread->CreateTime);
		SYSTEMTIME sysTime;
		FileTimeToSystemTime((FILETIME*)&thread->CreateTime, &sysTime);

		wprintf(L"| %13lu | %04d-%02d-%02d %02d:%02d:%02d    | %19llu | %8lu | 0x%016llX   | %-14ls |\n",
			(DWORD)thread->ClientId.UniqueThread,     
			sysTime.wYear, sysTime.wMonth, sysTime.wDay,
			sysTime.wHour, sysTime.wMinute, sysTime.wSecond,
			thread->KernelTime,
			thread->Priority,
			(ULONGLONG)thread->StartAddress,
			ThreadStateToString(thread->ThreadState)
		);

		if (i < currentProc->NumberOfThreads - 1) {
			wprintf(L"+---------------+------------------------+---------------------+----------+----------------------+----------------+\n");
		}
	}

	wprintf(L"+---------------+------------------------+---------------------+----------+----------------------+----------------+\n");
	wprintf(L"Total threads: %lu\n\n", currentProc->NumberOfThreads);

	wprintf(L"\n[+] done!\n");

	return EXIT_SUCCESS;
}
