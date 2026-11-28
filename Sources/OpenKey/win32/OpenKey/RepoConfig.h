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

/*
 * Repo GitHub mà bản OpenKey này dùng để:
 *  - đọc version.json và tải bản mới khi cập nhật (OpenKeyManager::checkUpdate, OpenKeyUpdate.exe),
 *  - mở các link "Mã nguồn", "Trang chủ", "Phiên bản mới".
 *
 * Đây là NƠI DUY NHẤT khai báo repo. Khi đổi repo, chỉ sửa OPENKEY_REPO.
 * File này dùng chung cho cả project OpenKey và OpenKeyUpdate.
 *
 * Lưu ý: cập nhật tự động đọc qua raw.githubusercontent.com và github.com/.../releases
 * mà không có token, nên repo PHẢI là Public thì cập nhật mới hoạt động.
 *
 * Phát hành bản mới (bản Windows): GitHub > Actions > Release > Run workflow > nhập số phiên bản (ví dụ 2.0.6).
 * Workflow .github/workflows/release.yml tự làm hết các việc sau (đừng làm tay, dễ lệch):
 *  - ghi số phiên bản vào OpenKey.rc và version.json ("latestWinVersion"),
 *  - build, rồi tạo release với tag = tên phiên bản (ví dụ 2.0.6, KHÔNG có chữ v) kèm:
 *      TechVKey<tên phiên bản>-Setup.exe   bản cài đặt (Inno Setup),
 *      TechVKey<tên phiên bản>-Windows.zip bản portable, TechVKey64.exe nằm ở GỐC file zip (TechVKeyUpdate.exe tải file này),
 *      OpenKey<tên phiên bản>-Windows.zip  gói cho updater CŨ (2.0.10 trở xuống, tên OpenKeyUpdate.exe): cùng các file
 *                                          đó nhưng giữ tên OpenKey64.exe; bản mới chạy lên sẽ tự đổi tên (OpenKeyHelper::migrateLegacyExeName),
 *  - cuối cùng mới đẩy version.json lên master để các máy bắt đầu thấy bản mới.
 * versionCode = major | minor << 8 | build << 16 (ví dụ 2.0.6 -> 393218); xem .github/scripts/release_tools.py.
 */
#define OPENKEY_REPO                  L"dangvien-dev/TechVKey"

#define OPENKEY_REPO_URL              L"https://github.com/" OPENKEY_REPO
#define OPENKEY_RELEASES_URL          OPENKEY_REPO_URL L"/releases"
#define OPENKEY_RELEASE_DOWNLOAD_URL  OPENKEY_REPO_URL L"/releases/download/"
#define OPENKEY_VERSION_JSON_URL      L"https://raw.githubusercontent.com/" OPENKEY_REPO L"/master/version.json"

/*
 * Tên các file thực thi. Từ 2.0.11 đổi từ OpenKey*.exe sang TechVKey*.exe; tên cũ chỉ còn dùng để nhận ra và
 * chuyển đổi bản cài cũ. Phải khớp với TargetName trong OpenKey.vcxproj / OpenKeyUpdate.vcxproj và
 * PACKAGE_FILES trong .github/scripts/release_tools.py.
 */
#define TECHVKEY_EXE_64               L"TechVKey64.exe"
#define TECHVKEY_EXE_32               L"TechVKey32.exe"
#define TECHVKEY_UPDATER_EXE          L"TechVKeyUpdate.exe"
#define TECHVKEY_ZIP_PREFIX           L"TechVKey"   //TechVKey<phiên bản>-Windows.zip

#define LEGACY_EXE_64                 L"OpenKey64.exe"
#define LEGACY_EXE_32                 L"OpenKey32.exe"
#define LEGACY_UPDATER_EXE            L"OpenKeyUpdate.exe"
