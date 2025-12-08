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

	wprintf(L"Input PID: ");
	scanf_s("%d", &PID);

	if (!doesProcessExist(PID)) {
		return EXIT_FAILURE;
	}



	return EXIT_SUCCESS;
}
