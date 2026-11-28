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
#pragma once
#include "stdafx.h"

extern int CF_RTF;
extern int CF_HTML;
extern int CF_OPENKEY;

class OpenKeyHelper {
private:
	static void openKey();
public:
	static void setRegInt(LPCTSTR key, const int& val);
	static int getRegInt(LPCTSTR key, const int& defaultValue);

	static void setRegBinary(LPCTSTR key, const BYTE* pData, const int& size);
	static BYTE* getRegBinary(LPCTSTR key, DWORD& outSize);

	static void registerRunOnStartup(const int& val);

	static LPTSTR getExecutePath();

	static string& getFrontMostAppExecuteName();
	static string& getLastAppExecuteName();

	static wstring getFullPath();

	static wstring getClipboardText(const int& type);
	//len is the number of WCHAR (including the NUL terminator); returns false if the clipboard could not be set
	static bool setClipboardText(LPCTSTR data, const int& len, const int& type);

	static bool quickConvert();

	static DWORD getVersionNumber();
	static wstring getVersionString();

	static wstring getContentOfUrl(LPCTSTR url);

	//Bản 2.0.10 trở xuống tên OpenKey64.exe / OpenKey32.exe. Nếu chính tiến trình này đang chạy bằng tên cũ:
	//chép sang TechVKey64.exe / TechVKey32.exe (và OpenKeyUpdate.exe -> TechVKeyUpdate.exe) rồi mở bản tên mới.
	//Trả về true khi đã mở bản tên mới: tiến trình này phải thoát ngay.
	static bool migrateLegacyExeName();
	//Gọi trong bản tên mới: xóa các file tên cũ còn sót (chạy nền, thử lại vài giây vì tiến trình cũ có thể chưa thoát hẳn).
	//Trả về true nếu thư mục có file tên cũ (để tạo lại lối tắt Desktop trỏ vào tên mới).
	static bool cleanupLegacyFiles();

	//Start TechVKeyUpdate.exe that sits next to this exe. Returns false if it could not be started.
	static bool launchUpdater();
	//gọi khi launchUpdater() thất bại: nói rõ đường dẫn + mã lỗi và đề nghị mở trang tải bản mới
	static void showUpdaterLaunchFailed(HWND parent);
};

