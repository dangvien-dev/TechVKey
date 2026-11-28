/*----------------------------------------------------------
OpenKey - The Cross platform Open source Vietnamese Keyboard application.

Copyright (C) 2019 Mai Vu Tuyen
Contact: maivutuyen.91@gmail.com
Github: https://github.com/tuyenvm/OpenKey
Fanpage: https://www.facebook.com/OpenKeyVN

This file is belong to the OpenKey project, Win32 version
which is released under GPL license.
You can fork, modify, improve this program. If you
redistribute your new version, it MUST be open source.
-----------------------------------------------------------*/
#include "OpenKeyHelper.h"
#include <stdarg.h>
#include <Urlmon.h>
#include <fstream>
#include <sstream>
#include "../RepoConfig.h"
#include "Theme.h"

#pragma comment(lib, "version.lib")
#pragma comment(lib, "Urlmon.lib")

static BYTE* _regData = 0;

static LPCTSTR sk = TEXT("SOFTWARE\\TuyenMai\\OpenKey");
static HKEY hKey;
static LPCTSTR _runOnStartupKeyPath = _T("Software\\Microsoft\\Windows\\CurrentVersion\\Run");
static TCHAR _executePath[MAX_PATH];
static bool _hasGetPath = false;

static DWORD _cacheProcessId = 0, _tempProcessId = 0;
static HWND _tempWnd;
static TCHAR _exePath[1024] = { 0 };
static LPCTSTR _exeName = _exePath;
static HANDLE _proc;
static string _exeNameUtf8 = "TheOpenKeyProject";
static string _unknownProgram = "UnknownProgram";

int CF_RTF = RegisterClipboardFormat(_T("Rich Text Format"));
int CF_HTML = RegisterClipboardFormat(_T("HTML Format"));
int CF_OPENKEY = RegisterClipboardFormat(_T("OpenKey Format"));

void OpenKeyHelper::openKey() {
	LONG nError = RegOpenKeyEx(HKEY_CURRENT_USER, sk, NULL, KEY_ALL_ACCESS, &hKey);
	if (nError == ERROR_FILE_NOT_FOUND) 	{
		nError = RegCreateKeyEx(HKEY_CURRENT_USER, sk, NULL, NULL, REG_OPTION_NON_VOLATILE, KEY_CREATE_SUB_KEY, NULL, &hKey, NULL);
	}
	if (nError) {
		LOG(L"result %d\n", nError);
	}
}

void OpenKeyHelper::setRegInt(LPCTSTR key, const int & val) {
	openKey();
	RegSetValueEx(hKey, key, 0, REG_DWORD, (LPBYTE)&val, sizeof(val));
	RegCloseKey(hKey);
}

int OpenKeyHelper::getRegInt(LPCTSTR key, const int & defaultValue) {
	openKey();
	int val = defaultValue;
	DWORD size = sizeof(val);
	if (ERROR_SUCCESS != RegQueryValueEx(hKey, key, 0, 0, (LPBYTE)&val, &size)) {
		val = defaultValue;
	}
	RegCloseKey(hKey);
	return val;
}

void OpenKeyHelper::setRegBinary(LPCTSTR key, const BYTE * pData, const int & size) {
	openKey();
	RegSetValueEx(hKey, key, 0, REG_BINARY, pData, size);
	RegCloseKey(hKey);
}

BYTE * OpenKeyHelper::getRegBinary(LPCTSTR key, DWORD& outSize) {
	openKey();
	if (_regData) {
		delete[] _regData;
		_regData = NULL;
	}
	DWORD size = 0;
	RegQueryValueEx(hKey, key, 0, 0, 0, &size);
	_regData = new BYTE[size];
	if (ERROR_SUCCESS != RegQueryValueEx(hKey, key, 0, 0, _regData, &size)) {
		delete[] _regData;
		_regData = NULL;
	}
	outSize = size;
	RegCloseKey(hKey);
	return _regData;
}

//Start a hidden process without waiting for it.
//Replaces WinExec, which only takes an ANSI command line: a UTF-8 path containing
//non-ASCII characters (a user folder with Vietnamese diacritics) was turned into garbage.
//(keep this file ASCII-only: it has no BOM, MSVC would read it with the ANSI code page)
static void runHidden(const wstring& commandLine) {
	wstring cmd = commandLine; //CreateProcessW may modify the buffer
	STARTUPINFOW si = { sizeof(si) };
	si.dwFlags = STARTF_USESHOWWINDOW;
	si.wShowWindow = SW_HIDE;
	PROCESS_INFORMATION pi = {};
	if (CreateProcessW(NULL, &cmd[0], NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
		CloseHandle(pi.hThread);
		CloseHandle(pi.hProcess);
	}
}

//Ten muc khoi dong cung Windows (gia tri trong khoa Run va ten task cua Task Scheduler).
//Ban 2.0.10 tro xuong dung ten "OpenKey": van xoa muc cu de khong chay 2 lan / tro vao OpenKey64.exe da bi xoa.
static LPCTSTR _runOnStartupName = _T("TechVKey");
static LPCTSTR _legacyRunOnStartupName = _T("OpenKey");

void OpenKeyHelper::registerRunOnStartup(const int& val) {
	HKEY hRunKey = NULL;
	if (ERROR_SUCCESS == RegOpenKeyEx(HKEY_CURRENT_USER, _runOnStartupKeyPath, 0, KEY_SET_VALUE, &hRunKey)) {
		RegDeleteValue(hRunKey, _legacyRunOnStartupName);
		RegCloseKey(hRunKey);
	}
	if (val) {
		//quote the path: it may contain spaces
		wstring quotedPath = L"\"" + getFullPath() + L"\"";
		if (vRunAsAdmin) {
			runHidden(L"schtasks /delete /tn OpenKey /f");
			//schtasks needs the inner quotes escaped: /tr "\"C:\path with space\TechVKey64.exe\""
			runHidden(L"schtasks /create /sc onlogon /tn TechVKey /rl highest /tr \"\\\"" + getFullPath() + L"\\\"\" /f");
		} else {
			if (ERROR_SUCCESS == RegOpenKeyEx(HKEY_CURRENT_USER, _runOnStartupKeyPath, 0, KEY_SET_VALUE, &hRunKey)) {
				RegSetValueEx(hRunKey, _runOnStartupName, 0, REG_SZ, (const BYTE*)quotedPath.c_str(), ((DWORD)quotedPath.size() + 1) * sizeof(TCHAR));
				RegCloseKey(hRunKey);
			}
		}
	} else {
		if (ERROR_SUCCESS == RegOpenKeyEx(HKEY_CURRENT_USER, _runOnStartupKeyPath, 0, KEY_SET_VALUE, &hRunKey)) {
			RegDeleteValue(hRunKey, _runOnStartupName);
			RegCloseKey(hRunKey);
		}
		runHidden(L"schtasks /delete /tn TechVKey /f");
		runHidden(L"schtasks /delete /tn OpenKey /f");
	}
}

LPTSTR OpenKeyHelper::getExecutePath() {
	if (!_hasGetPath) {
		HMODULE hModule = GetModuleHandleW(NULL);
		GetModuleFileNameW(hModule, _executePath, MAX_PATH);
		_hasGetPath = true;
	}
	return _executePath;
}

string& OpenKeyHelper::getFrontMostAppExecuteName() {
	_tempWnd = GetForegroundWindow();
	_tempProcessId = 0;
	GetWindowThreadProcessId(_tempWnd, &_tempProcessId);
	if (_tempProcessId == 0) { //no foreground window right now (e.g. while switching): keep the last known app
		return _exeNameUtf8;
	}
	if (_tempProcessId == _cacheProcessId) {
		return _exeNameUtf8;
	}
	_cacheProcessId = _tempProcessId;
	//Clear first: if the query below fails, _exePath would otherwise keep the PREVIOUS app's path
	//and the smart-switch settings of that app would be applied to this one.
	_exePath[0] = 0;
	//PROCESS_QUERY_LIMITED_INFORMATION is enough for GetProcessImageFileName and, unlike
	//PROCESS_QUERY_INFORMATION, also works for elevated processes when OpenKey is not run as admin.
	_proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, _tempProcessId);
	if (_proc != NULL) {
		GetProcessImageFileName((HMODULE)_proc, _exePath, 1024);
		CloseHandle(_proc);
	}

	if (wcscmp(_exePath, _T("")) == 0) {
		_cacheProcessId = 0; //don't cache a failed lookup, otherwise the cached branch above returns the previous app's name
		return _unknownProgram;
	}
	LPCTSTR lastSlash = _tcsrchr(_exePath, '\\');
	_exeName = lastSlash ? lastSlash + 1 : _exePath;
	if (wcscmp(_exeName, TECHVKEY_EXE_64) == 0 ||
		wcscmp(_exeName, TECHVKEY_EXE_32) == 0 ||
		wcscmp(_exeName, LEGACY_EXE_64) == 0 ||
		wcscmp(_exeName, LEGACY_EXE_32) == 0 || 
		wcscmp(_exeName, _T("explorer.exe")) == 0) {
		return _exeNameUtf8;
	}
	int size_needed = WideCharToMultiByte(CP_UTF8, 0, _exeName, (int)lstrlen(_exeName), NULL, 0, NULL, NULL);
	std::string strTo(size_needed, 0);
	WideCharToMultiByte(CP_UTF8, 0, _exeName, (int)lstrlen(_exeName), &strTo[0], size_needed, NULL, NULL);
	_exeNameUtf8 = strTo;
	//LOG(L"%s\n", utf8ToWideString(_exeNameUtf8).c_str());
	return _exeNameUtf8;
}

string & OpenKeyHelper::getLastAppExecuteName() {
	if (!vUseSmartSwitchKey)
		return getFrontMostAppExecuteName();
	return _exeNameUtf8;
}

wstring OpenKeyHelper::getFullPath() {
	HMODULE hModule = GetModuleHandle(NULL);
	TCHAR path[MAX_PATH];
	GetModuleFileName(hModule, path, MAX_PATH);
	wstring rs(path);
	return rs;
}

wstring OpenKeyHelper::getClipboardText(const int& type) {
	// Try opening the clipboard
	if (!OpenClipboard(nullptr)) {
		return _T("");
	}

	// Get handle of clipboard object for ANSI text
	HANDLE hData = GetClipboardData(type);
	if (hData == nullptr) {
		return _T("");
	}

	// Lock the handle to get the actual text pointer
	wchar_t * pszText = static_cast<wchar_t*>(GlobalLock(hData));
	if (pszText == nullptr) {
		return _T("");
	}

	// Save text in a string class instance
	wstring text(pszText);
	
	// Release the lock
	GlobalUnlock(hData);

	// Release the clipboard
	CloseClipboard();
	
	return text;
}

bool OpenKeyHelper::setClipboardText(LPCTSTR data, const int & len, const int& type) {
	HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, len * sizeof(WCHAR));
	if (hMem == NULL) {
		return false;
	}
	void* pMem = GlobalLock(hMem);
	if (pMem == NULL) {
		GlobalFree(hMem);
		return false;
	}
	memcpy(pMem, data, len * sizeof(WCHAR));
	GlobalUnlock(hMem);

	//another process (clipboard manager, remote desktop,...) may hold the clipboard for a few ms
	bool opened = false;
	for (int attempt = 0; attempt < 5 && !opened; attempt++) {
		opened = OpenClipboard(NULL) != FALSE;
		if (!opened) {
			Sleep(2);
		}
	}
	if (!opened) {
		GlobalFree(hMem);
		return false;
	}
	EmptyClipboard();
	bool ok = SetClipboardData(type, hMem) != NULL;
	CloseClipboard();
	if (!ok) {
		GlobalFree(hMem); //the system only takes ownership when SetClipboardData succeeds
	}
	return ok;
}

bool OpenKeyHelper::quickConvert() {
	//read data from clipboard
	//support Unicode raw string, Rich Text Format and HTML

	if (!OpenClipboard(nullptr)) {
		return false;
	}

	string dataHTML;
	wstring dataUnicode;

	//HTML; read the data while the memory is locked
	HANDLE hData = GetClipboardData(CF_HTML);
	if (hData) {
		const char* pHTML = static_cast<const char*>(GlobalLock(hData));
		if (pHTML) {
			dataHTML = convertUtil(string(pHTML));
			GlobalUnlock(hData);
		}
	}

	//UNICODE
	hData = GetClipboardData(CF_UNICODETEXT);
	if (hData) {
		const wchar_t* pUnicode = static_cast<const wchar_t*>(GlobalLock(hData));
		if (pUnicode) {
			dataUnicode = utf8ToWideString(convertUtil(wideStringToUtf8(wstring(pUnicode))));
			GlobalUnlock(hData);
		}
	}

	//Nothing we can convert (empty clipboard, image, file list,...): leave the clipboard as it is,
	//EmptyClipboard() below would destroy the user's data.
	if (dataHTML.empty() && dataUnicode.empty()) {
		CloseClipboard();
		return false;
	}

	//the clipboard is already open (OpenClipboard above)
	EmptyClipboard();

	//Only put back the formats that were really on the clipboard: an empty CF_HTML entry makes
	//rich-text targets (Word, browsers) paste nothing instead of falling back to the plain text.
	auto putData = [](UINT format, const void* src, size_t bytes) {
		HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, bytes);
		if (hMem == NULL) {
			return;
		}
		void* pMem = GlobalLock(hMem);
		if (pMem == NULL) {
			GlobalFree(hMem);
			return;
		}
		memcpy(pMem, src, bytes);
		GlobalUnlock(hMem);
		if (SetClipboardData(format, hMem) == NULL) {
			GlobalFree(hMem);
		}
	};
	if (!dataHTML.empty()) {
		putData(CF_HTML, dataHTML.c_str(), (dataHTML.size() + 1) * sizeof(char));
	}
	if (!dataUnicode.empty()) {
		putData(CF_UNICODETEXT, dataUnicode.c_str(), (dataUnicode.size() + 1) * sizeof(wchar_t));
	}

	CloseClipboard();
	return true;
}

DWORD OpenKeyHelper::getVersionNumber() {
	// get the filename of the executable containing the version resource
	TCHAR szFilename[MAX_PATH + 1] = { 0 };
	if (GetModuleFileName(NULL, szFilename, MAX_PATH) == 0) {
		return 0;
	}

	// allocate a block of memory for the version info
	DWORD dummy;
	UINT dwSize = GetFileVersionInfoSize(szFilename, &dummy);
	if (dwSize == 0) {
		return 0;
	}
	std::vector<BYTE> data(dwSize);

	// load the version info
	if (!GetFileVersionInfo(szFilename, NULL, dwSize, &data[0])) {
		return 0;
	}

	LPBYTE lpBuffer = NULL;

	if (VerQueryValue(&data[0], _T("\\"), (VOID FAR * FAR*) & lpBuffer, &dwSize)) {
		if (dwSize) {
			VS_FIXEDFILEINFO* verInfo = (VS_FIXEDFILEINFO*)lpBuffer;
			if (verInfo->dwSignature == 0xfeef04bd) {
				return ((verInfo->dwFileVersionMS >> 16) & 0xffff) |
					(((verInfo->dwFileVersionMS >> 0) & 0xffff) << 8) |
					(((verInfo->dwFileVersionLS >> 16) & 0xffff) << 16);
			}
		}
	}

	return 0;
}

wstring OpenKeyHelper::getVersionString() {
	TCHAR versionBuffer[MAX_PATH];
	DWORD ver = getVersionNumber();
	wsprintfW(versionBuffer, _T("%d.%d.%d"), ver & 0xFF, (ver>>8) & 0xFF, (ver >> 16) & 0xFF);
	return wstring(versionBuffer);

	// get the filename of the executable containing the version resource
	TCHAR szFilename[MAX_PATH + 1] = { 0 };
	if (GetModuleFileName(NULL, szFilename, MAX_PATH) == 0) { 
		return _T("");
	}
}

// ---------- đổi tên file thực thi OpenKey*.exe -> TechVKey*.exe (từ 2.0.11) ----------

static bool isFile(const wstring& path) {
	DWORD attr = GetFileAttributesW(path.c_str());
	return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

//FILEVERSION của một file .exe (0 nếu không đọc được), dạng MS << 32 | LS để so sánh trực tiếp
static ULONGLONG fileVersionOf(const wstring& path) {
	DWORD dummy = 0;
	DWORD size = GetFileVersionInfoSizeW(path.c_str(), &dummy);
	if (size == 0) {
		return 0;
	}
	std::vector<BYTE> data(size);
	if (!GetFileVersionInfoW(path.c_str(), 0, size, &data[0])) {
		return 0;
	}
	VS_FIXEDFILEINFO* info = NULL;
	UINT len = 0;
	if (!VerQueryValueW(&data[0], L"\\", (LPVOID*)&info, &len) || info == NULL || len < sizeof(VS_FIXEDFILEINFO) ||
		info->dwSignature != 0xfeef04bd) {
		return 0;
	}
	return ((ULONGLONG)info->dwFileVersionMS << 32) | info->dwFileVersionLS;
}

//tách đường dẫn đầy đủ của exe đang chạy thành thư mục (có dấu \ ở cuối) và tên file
static bool splitSelfPath(wstring& dir, wstring& name) {
	wstring full = OpenKeyHelper::getFullPath();
	size_t slash = full.find_last_of(L"\\/");
	if (slash == wstring::npos) {
		return false;
	}
	dir = full.substr(0, slash + 1);
	name = full.substr(slash + 1);
	return true;
}

//chép src sang dst nếu dst chưa có hoặc là bản cũ hơn (không bao giờ đè bản mới hơn bằng bản cũ)
static bool copyIfNewer(const wstring& src, const wstring& dst) {
	if (!isFile(src)) {
		return false;
	}
	if (isFile(dst) && fileVersionOf(src) <= fileVersionOf(dst)) {
		return true;
	}
	return CopyFileW(src.c_str(), dst.c_str(), FALSE) != FALSE;
}

bool OpenKeyHelper::migrateLegacyExeName() {
	wstring dir, name;
	if (!splitSelfPath(dir, name)) {
		return false;
	}
	bool is64;
	if (_wcsicmp(name.c_str(), LEGACY_EXE_64) == 0) {
		is64 = true;
	} else if (_wcsicmp(name.c_str(), LEGACY_EXE_32) == 0) {
		is64 = false;
	} else {
		return false;
	}
	if (FindWindow(APP_CLASS, NULL) != NULL) {
		return false; //đã có bản đang chạy: để AppDelegate::run xử lý như bình thường
	}

	wstring newExe = dir + (is64 ? TECHVKEY_EXE_64 : TECHVKEY_EXE_32);
	if (!copyIfNewer(dir + name, newExe)) {
		return false; //thư mục không ghi được: cứ chạy bằng tên cũ
	}
	//updater và bản kiến trúc còn lại (nếu có) cũng sang tên mới
	copyIfNewer(dir + LEGACY_UPDATER_EXE, dir + TECHVKEY_UPDATER_EXE);
	if (is64) {
		copyIfNewer(dir + LEGACY_EXE_32, dir + TECHVKEY_EXE_32);
	} else {
		copyIfNewer(dir + LEGACY_EXE_64, dir + TECHVKEY_EXE_64);
	}

	wstring cmd = L"\"" + newExe + L"\"";
	STARTUPINFOW si = { sizeof(si) };
	PROCESS_INFORMATION pi = {};
	if (CreateProcessW(newExe.c_str(), &cmd[0], NULL, NULL, FALSE, 0, NULL, dir.c_str(), &si, &pi)) {
		CloseHandle(pi.hThread);
		CloseHandle(pi.hProcess);
		return true;
	}
	return (INT_PTR)ShellExecuteW(NULL, L"open", newExe.c_str(), NULL, dir.c_str(), SW_SHOWNORMAL) > 32;
}

static DWORD WINAPI cleanupLegacyFilesThread(LPVOID param) {
	wstring* dirPtr = (wstring*)param;
	wstring dir = *dirPtr;
	delete dirPtr;
	//(file tên cũ, file tên mới): chỉ xóa file cũ khi đã có file tên mới tương ứng
	const LPCWSTR pairs[][2] = {
		{ LEGACY_EXE_64, TECHVKEY_EXE_64 },
		{ LEGACY_EXE_32, TECHVKEY_EXE_32 },
		{ LEGACY_UPDATER_EXE, TECHVKEY_UPDATER_EXE },
	};
	//tiến trình cũ (OpenKey64.exe vừa mở bản này, hoặc OpenKeyUpdate.exe) có thể chưa thoát hẳn: thử lại tới ~15 giây
	for (int attempt = 0; attempt < 30; attempt++) {
		bool pending = false;
		for (const auto& p : pairs) {
			wstring oldFile = dir + p[0];
			if (isFile(oldFile) && isFile(dir + p[1]) && !DeleteFileW(oldFile.c_str())) {
				pending = true;
			}
		}
		DeleteFileW((dir + LEGACY_UPDATER_EXE L".old").c_str()); //bản sao lưu do updater cũ để lại
		if (!pending) {
			break;
		}
		Sleep(500);
	}
	return 0;
}

bool OpenKeyHelper::cleanupLegacyFiles() {
	wstring dir, name;
	if (!splitSelfPath(dir, name)) {
		return false;
	}
	if (_wcsicmp(name.c_str(), TECHVKEY_EXE_64) != 0 && _wcsicmp(name.c_str(), TECHVKEY_EXE_32) != 0) {
		return false;
	}
	bool hadLegacy = isFile(dir + LEGACY_EXE_64) || isFile(dir + LEGACY_EXE_32);
	if (!hadLegacy && !isFile(dir + LEGACY_UPDATER_EXE) && !isFile(dir + LEGACY_UPDATER_EXE L".old")) {
		return false;
	}
	HANDLE t = CreateThread(NULL, 0, cleanupLegacyFilesThread, new wstring(dir), 0, NULL);
	if (t != NULL) {
		CloseHandle(t);
	}
	return hadLegacy;
}

//kết quả lần mở TechVKeyUpdate.exe gần nhất, để báo lỗi cho rõ
static wstring _updaterPath;
static DWORD _updaterError = 0;

bool OpenKeyHelper::launchUpdater() {
	//Don't use GetCurrentDirectory: when OpenKey is started at logon (Run key / Task Scheduler)
	//the working directory is C:\Windows\System32, not the folder of the exe.
	wstring dir = getFullPath();
	size_t slash = dir.find_last_of(L"\\/");
	if (slash == wstring::npos) {
		_updaterPath.clear();
		_updaterError = ERROR_PATH_NOT_FOUND;
		return false;
	}
	dir.resize(slash + 1); //keep the trailing backslash
	wstring updater = dir + TECHVKEY_UPDATER_EXE;
	//bản cài cũ chưa được đổi tên (thư mục không ghi được lúc chuyển đổi): dùng updater tên cũ
	if (GetFileAttributesW(updater.c_str()) == INVALID_FILE_ATTRIBUTES &&
		GetFileAttributesW((dir + LEGACY_UPDATER_EXE).c_str()) != INVALID_FILE_ATTRIBUTES) {
		updater = dir + LEGACY_UPDATER_EXE;
	}
	_updaterPath = updater;
	_updaterError = 0;

	//CreateProcess trước: không đi qua Attachment Manager / SmartScreen của shell, nên file tải từ internet
	//(có Mark of the Web) không bị cảnh báo hoặc chặn khi được mở từ một tiến trình chạy nền.
	//The updater replaces files relative to its working directory, so start it in our folder.
	wstring cmd = L"\"" + updater + L"\"";
	STARTUPINFOW si;
	ZeroMemory(&si, sizeof(si));
	si.cb = sizeof(si);
	PROCESS_INFORMATION pi;
	ZeroMemory(&pi, sizeof(pi));
	if (CreateProcessW(updater.c_str(), &cmd[0], NULL, NULL, FALSE, 0, NULL, dir.c_str(), &si, &pi)) {
		CloseHandle(pi.hThread);
		CloseHandle(pi.hProcess);
		return true;
	}
	DWORD createError = GetLastError();

	//dự phòng: ShellExecute như trước (xử lý được trường hợp file cần nâng quyền)
	INT_PTR result = (INT_PTR)ShellExecuteW(NULL, L"open", updater.c_str(), NULL, dir.c_str(), SW_SHOWNORMAL);
	if (result > 32) {
		return true;
	}
	_updaterError = createError != 0 ? createError : (DWORD)result;
	return false;
}

void OpenKeyHelper::showUpdaterLaunchFailed(HWND parent) {
	bool missing = _updaterPath.empty() || GetFileAttributesW(_updaterPath.c_str()) == INVALID_FILE_ATTRIBUTES;
	wstring msg;
	if (missing) {
		msg = L"Không tìm thấy " TECHVKEY_UPDATER_EXE L" trong thư mục của chương trình:\n" + _updaterPath +
			L"\n\nHãy chép " TECHVKEY_UPDATER_EXE L" vào cùng thư mục với " TECHVKEY_EXE_64 L" rồi thử lại.";
	} else {
		msg = L"Windows không cho chạy:\n" + _updaterPath + L"\n(mã lỗi " + std::to_wstring(_updaterError) + L")" +
			L"\n\nNếu file tải từ internet: chuột phải file > Properties > tích Unblock > OK, rồi thử lại. "
			L"Cũng nên kiểm tra phần mềm diệt virus.";
	}
	msg += L"\n\nBạn có muốn mở trang tải bản mới để cập nhật thủ công không?";
	if (Theme::messageBox(parent, msg.c_str(), L"TechVKey Update", MB_ICONERROR | MB_YESNO) == IDYES) {
		ShellExecuteW(NULL, L"open", OPENKEY_RELEASES_URL, NULL, NULL, SW_SHOWNORMAL);
	}
}

wstring OpenKeyHelper::getContentOfUrl(LPCTSTR url){
	//GetTempPath2 only exists on Windows 11 / Server 2022; importing it stops the exe from loading on Windows 10.
	//GetTempPath returns the path with a trailing backslash.
	WCHAR tempDir[MAX_PATH];
	DWORD tempDirLen = GetTempPathW(MAX_PATH, tempDir);
	if (tempDirLen == 0 || tempDirLen >= MAX_PATH) {
		return L"";
	}
	wstring path = wstring(tempDir) + L"_OpenKey.tempf";
	HRESULT res = URLDownloadToFile(NULL, url, path.c_str(), 0, NULL);

	if (res == S_OK) {
		std::wifstream t(path.c_str());
		std::wstringstream buffer;
		buffer << t.rdbuf();
		t.close();
		DeleteFile(path.c_str());
		return buffer.str();
	} else if (res == E_OUTOFMEMORY) {
		
	} else if (res == INET_E_DOWNLOAD_FAILURE) {
		
	} else {
		
	}
	return L"";
}