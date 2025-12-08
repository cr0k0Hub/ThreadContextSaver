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
	DWORD PID;
	wprintf(L"Input PID: ");
	scanf_s("%d", &PID);

	doesProcessExist(PID);

	return EXIT_SUCCESS;
}
