/*
 * (C) 2026 see Authors.txt
 *
 * This file is part of MPC-Kelpie.
 *
 * MPC-Kelpie is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 3 of the License, or
 * (at your option) any later version.
 *
 * MPC-Kelpie is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "stdafx.h"
#include "KelpieUpdater.h"
#include "KelpieUpdateKeys.h"
#include "mpc-hc_config.h"

#include <bcrypt.h>
#include <filesystem>
#include <regex>
#include <shellapi.h>
#include <thread>
#include <vector>
#include <wincrypt.h>
#include <wininet.h>

namespace
{
    // Uninstall key of the x64 installer, see AppId in distrib/mpc-hc_setup.iss
    constexpr wchar_t UNINSTALL_KEY[] = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\{E093B0D9-EBD0-4D1B-96DF-4CDB164873B9}_is1";
    constexpr wchar_t FOLDER_PREFIX[] = L"MPC-Kelpie-Update-";
    constexpr DWORD MAX_INSTALLER_SIZE = 256 * 1024 * 1024;

    struct AlgorithmCloser {
        void operator()(void* h) const { BCryptCloseAlgorithmProvider(h, 0); }
    };
    struct HashDestroyer {
        void operator()(void* h) const { BCryptDestroyHash(h); }
    };
    struct KeyDestroyer {
        void operator()(void* h) const { BCryptDestroyKey(h); }
    };
    struct InternetCloser {
        void operator()(void* h) const { InternetCloseHandle(h); }
    };
    using AlgorithmHandle = std::unique_ptr<void, AlgorithmCloser>;
    using HashHandle = std::unique_ptr<void, HashDestroyer>;
    using KeyHandle = std::unique_ptr<void, KeyDestroyer>;
    using InternetHandle = std::unique_ptr<void, InternetCloser>;

    AlgorithmHandle OpenAlgorithm(LPCWSTR id)
    {
        BCRYPT_ALG_HANDLE hAlgorithm = nullptr;
        if (!BCRYPT_SUCCESS(BCryptOpenAlgorithmProvider(&hAlgorithm, id, nullptr, 0))) {
            hAlgorithm = nullptr;
        }
        return AlgorithmHandle(hAlgorithm);
    }

    // SHA-256 of the data that read() returns piece by piece, empty at the end
    template <class Read>
    bool Sha256(Read read, std::vector<BYTE>& digest)
    {
        AlgorithmHandle algorithm = OpenAlgorithm(BCRYPT_SHA256_ALGORITHM);
        BCRYPT_HASH_HANDLE hHash = nullptr;
        if (!algorithm || !BCRYPT_SUCCESS(BCryptCreateHash(algorithm.get(), &hHash, nullptr, 0, nullptr, 0, 0))) {
            return false;
        }
        HashHandle hash(hHash);

        std::vector<BYTE> data;
        for (;;) {
            if (!read(data)) {
                return false;
            }
            if (data.empty()) {
                break;
            }
            if (!BCRYPT_SUCCESS(BCryptHashData(hash.get(), data.data(), (ULONG)data.size(), 0))) {
                return false;
            }
        }

        digest.resize(32);
        return BCRYPT_SUCCESS(BCryptFinishHash(hash.get(), digest.data(), (ULONG)digest.size(), 0));
    }

    bool HashFile(HANDLE hFile, std::string& hex)
    {
        LARGE_INTEGER start = {};
        if (!SetFilePointerEx(hFile, start, nullptr, FILE_BEGIN)) {
            return false;
        }

        std::vector<BYTE> digest;
        auto read = [hFile](std::vector<BYTE>& data) {
            DWORD size = 0;
            data.resize(64 * 1024);
            const bool success = !!ReadFile(hFile, data.data(), (DWORD)data.size(), &size, nullptr);
            data.resize(size);
            return success;
        };
        if (!Sha256(read, digest)) {
            return false;
        }

        hex.clear();
        for (BYTE b : digest) {
            hex += "0123456789abcdef"[b >> 4];
            hex += "0123456789abcdef"[b & 15];
        }
        return true;
    }

    // signature is r and s, 32 bytes each
    bool IsSignedBy(const unsigned char(&key)[64], std::vector<BYTE>& digest, std::vector<BYTE>& signature)
    {
        std::vector<BYTE> blob(sizeof(BCRYPT_ECCKEY_BLOB) + sizeof(key));
        auto header = reinterpret_cast<BCRYPT_ECCKEY_BLOB*>(blob.data());
        header->dwMagic = BCRYPT_ECDSA_PUBLIC_P256_MAGIC;
        header->cbKey = sizeof(key) / 2;
        std::copy(std::begin(key), std::end(key), blob.begin() + sizeof(BCRYPT_ECCKEY_BLOB));

        AlgorithmHandle algorithm = OpenAlgorithm(BCRYPT_ECDSA_P256_ALGORITHM);
        BCRYPT_KEY_HANDLE hKey = nullptr;
        if (!algorithm || !BCRYPT_SUCCESS(BCryptImportKeyPair(algorithm.get(), nullptr, BCRYPT_ECCPUBLIC_BLOB, &hKey,
                                                              blob.data(), (ULONG)blob.size(), 0))) {
            return false;
        }
        KeyHandle publicKey(hKey);

        return BCRYPT_SUCCESS(BCryptVerifySignature(publicKey.get(), nullptr, digest.data(), (ULONG)digest.size(),
                                                    signature.data(), (ULONG)signature.size(), 0));
    }

    std::wstring GetFileURL(const KelpieRelease& release, const std::wstring& name)
    {
        return DOWNLOAD_URL L"/download/" + std::wstring(release.tag.begin(), release.tag.end()) + L"/" + name;
    }

    std::wstring GetFileName(const KelpieRelease& release, LPCWSTR extension)
    {
        return L"MPC-Kelpie." + std::wstring(release.version.begin(), release.version.end()) + L".x64." + extension;
    }

    std::wstring GetTempFolder()
    {
        wchar_t path[MAX_PATH + 1];
        const DWORD length = GetTempPathW(_countof(path), path);
        return (length > 0 && length < _countof(path)) ? std::wstring(path, length) : std::wstring();
    }
}

bool KelpieUpdater::ReadVersionFile(const std::string& text, KelpieRelease& release)
{
    if (text.size() > MAX_VERSION_FILE_SIZE) {
        return false;
    }

    // Four lines that end with LF or CRLF, the end of the last line is optional
    std::vector<std::string> lines(1);
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] == '\n') {
            lines.emplace_back();
        } else if (text[i] != '\r' || i + 1 == text.size() || text[i + 1] != '\n') {
            lines.back() += text[i];
        }
    }
    if (lines.back().empty()) {
        lines.pop_back();
    }
    if (lines.size() != 4) {
        return false;
    }

    // The same expressions as in contrib/kelpie-sign.py
    const std::string number = "(?:0|[1-9][0-9]{0,4})";
    if (!std::regex_match(lines[0], std::regex(number + "(?:\\." + number + "){3}"))) {
        return false;
    }
    const std::string base = std::regex_replace(lines[0].substr(0, lines[0].rfind('.')), std::regex("\\."), "\\.");
    if (!std::regex_match(lines[1], std::regex("kelpie-" + base + "(?:\\." + number + ")?-[1-9][0-9]{0,4}"))
            || !std::regex_match(lines[2], std::regex("[0-9a-f]{64}"))
            || !std::regex_match(lines[3], std::regex("[A-Za-z0-9+/]{85}[AQgw]=="))) {
        return false;
    }

    std::vector<BYTE> signature(64);
    DWORD signatureSize = (DWORD)signature.size();
    if (!CryptStringToBinaryA(lines[3].c_str(), (DWORD)lines[3].size(), CRYPT_STRING_BASE64, signature.data(), &signatureSize, nullptr, nullptr)
            || signatureSize != signature.size()) {
        return false;
    }

    // The signed text always has LF line endings
    std::string signedText = lines[0] + "\n" + lines[1] + "\n" + lines[2] + "\n";
    std::vector<BYTE> digest;
    auto read = [&signedText](std::vector<BYTE>& data) {
        data.assign(signedText.begin(), signedText.end());
        signedText.clear();
        return true;
    };
    if (!Sha256(read, digest)) {
        return false;
    }

    for (const auto& key : KELPIE_UPDATE_KEYS) {
        if (IsSignedBy(key, digest, signature)) {
            release = { lines[0], lines[1], lines[2] };
            return true;
        }
    }
    return false;
}

bool KelpieUpdater::IsInstalled()
{
#ifdef _WIN64
    wchar_t installFolder[MAX_PATH] = {};
    DWORD size = sizeof(installFolder);
    if (RegGetValueW(HKEY_LOCAL_MACHINE, UNINSTALL_KEY, L"InstallLocation", RRF_RT_REG_SZ, nullptr, installFolder, &size) != ERROR_SUCCESS) {
        return false;
    }

    wchar_t program[MAX_PATH] = {};
    const DWORD length = GetModuleFileNameW(nullptr, program, _countof(program));
    if (length == 0 || length == _countof(program)) {
        return false;
    }

    std::error_code error;
    return std::filesystem::equivalent(installFolder, std::filesystem::path(program).parent_path(), error) && !error;
#else
    return false; // there are only x64 releases
#endif
}

std::wstring KelpieUpdater::GetPortableURL(const KelpieRelease& release)
{
#ifdef _WIN64
    return GetFileURL(release, GetFileName(release, L"zip"));
#else
    return DOWNLOAD_URL;
#endif
}

void KelpieUpdater::DeleteOldInstallers()
{
    const std::wstring temp = GetTempFolder();
    if (temp.empty()) {
        return;
    }

    auto forEach = [](const std::wstring& pattern, auto action) {
        WIN32_FIND_DATAW data;
        HANDLE hFind = FindFirstFileW(pattern.c_str(), &data);
        if (hFind != INVALID_HANDLE_VALUE) {
            do {
                action(data);
            } while (FindNextFileW(hFind, &data));
            FindClose(hFind);
        }
    };

    // The name of the folder has the id of the player that made it, see KelpieInstaller::Download()
    auto isPlayerRunning = [](LPCWSTR folderName) {
        const DWORD processId = wcstoul(folderName + _countof(FOLDER_PREFIX) - 1, nullptr, 10);
        HANDLE hProcess = OpenProcess(SYNCHRONIZE, FALSE, processId);
        if (!hProcess) {
            return false;
        }
        const bool running = WaitForSingleObject(hProcess, 0) == WAIT_TIMEOUT;
        CloseHandle(hProcess);
        return running;
    };

    forEach(temp + FOLDER_PREFIX + L"*", [&](const WIN32_FIND_DATAW& folder) {
        if ((folder.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) == FILE_ATTRIBUTE_DIRECTORY
                && !isPlayerRunning(folder.cFileName)) {
            const std::wstring path = temp + folder.cFileName;
            forEach(path + L"\\MPC-Kelpie.*.exe", [&](const WIN32_FIND_DATAW& file) {
                DeleteFileW((path + L"\\" + file.cFileName).c_str());
            });
            RemoveDirectoryW(path.c_str());
        }
    });
}

std::shared_ptr<KelpieInstaller> KelpieInstaller::StartDownload(const KelpieRelease& release)
{
    auto installer = std::make_shared<KelpieInstaller>(release);
    try {
        // The player can exit while this thread waits on the network, so it must not touch the app
        std::thread([installer]() {
            try {
                installer->m_status = installer->Download();
            } catch (const std::exception&) {
                installer->m_status = DOWNLOAD_ERROR;
            }
        }).detach();
    } catch (const std::system_error&) {
        installer->m_status = DOWNLOAD_ERROR;
    }
    return installer;
}

KelpieInstaller::KelpieInstaller(const KelpieRelease& release)
    : m_release(release)
{
}

KelpieInstaller::~KelpieInstaller()
{
    if (m_hFile != INVALID_HANDLE_VALUE) {
        CloseHandle(m_hFile);
    }
    if (!m_folder.empty()) {
        DeleteFileW(m_path.c_str());
        RemoveDirectoryW(m_folder.c_str());
    }
}

KelpieInstaller::Status KelpieInstaller::Download()
{
    KelpieUpdater::DeleteOldInstallers();

    // A new and empty folder, so that the installer finds no other files next to it
    const std::wstring temp = GetTempFolder();
    const std::wstring folder = temp + FOLDER_PREFIX + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount64());
    if (temp.empty() || !CreateDirectoryW(folder.c_str(), nullptr)) {
        return DOWNLOAD_ERROR;
    }
    m_folder = folder;
    m_path = folder + L"\\" + GetFileName(m_release, L"exe");

    if (!DownloadFile()) {
        return DOWNLOAD_ERROR;
    }

    // From here on the file cannot be changed: it stays open until the installer has finished
    m_hFile = CreateFileW(m_path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    std::string hash;
    if (m_hFile == INVALID_HANDLE_VALUE || !HashFile(m_hFile, hash)) {
        return DOWNLOAD_ERROR;
    }
    return hash == m_release.installerHash ? READY : VERIFY_ERROR;
}

bool KelpieInstaller::DownloadFile()
{
    InternetHandle session(InternetOpenW(L"MPC-Kelpie", INTERNET_OPEN_TYPE_PRECONFIG, nullptr, nullptr, 0));
    if (!session) {
        return false;
    }
    DWORD timeout = 15000;
    InternetSetOptionW(session.get(), INTERNET_OPTION_CONNECT_TIMEOUT, &timeout, sizeof(timeout));
    InternetSetOptionW(session.get(), INTERNET_OPTION_SEND_TIMEOUT, &timeout, sizeof(timeout));
    InternetSetOptionW(session.get(), INTERNET_OPTION_RECEIVE_TIMEOUT, &timeout, sizeof(timeout));

    const std::wstring url = GetFileURL(m_release, GetFileName(m_release, L"exe"));
    InternetHandle request(InternetOpenUrlW(session.get(), url.c_str(), nullptr, 0,
                                            INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE | INTERNET_FLAG_NO_COOKIES | INTERNET_FLAG_NO_UI, 0));
    if (!request) {
        return false;
    }

    auto queryNumber = [&request](DWORD info) {
        DWORD value = 0, valueSize = sizeof(value);
        return HttpQueryInfoW(request.get(), info | HTTP_QUERY_FLAG_NUMBER, &value, &valueSize, nullptr) ? value : 0;
    };
    const DWORD fileSize = queryNumber(HTTP_QUERY_CONTENT_LENGTH);
    if (queryNumber(HTTP_QUERY_STATUS_CODE) != HTTP_STATUS_OK || fileSize == 0 || fileSize > MAX_INSTALLER_SIZE) {
        return false;
    }

    std::vector<BYTE> buffer(64 * 1024);
    HANDLE hFile = CreateFileW(m_path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hFile == INVALID_HANDLE_VALUE) {
        return false;
    }

    DWORD received = 0;
    bool success = false;
    while (!m_cancel) {
        DWORD size = 0, written = 0;
        if (!InternetReadFile(request.get(), buffer.data(), (DWORD)buffer.size(), &size)) {
            break;
        }
        if (size == 0) {
            success = received == fileSize; // shorter if the connection was lost
            break;
        }
        if (size > fileSize - received || !WriteFile(hFile, buffer.data(), size, &written, nullptr) || written != size) {
            break;
        }
        received += size;
        m_percent = (unsigned)(received * 100ull / fileSize);
    }

    return CloseHandle(hFile) && success;
}

bool KelpieInstaller::Run(HWND hWnd)
{
    if (m_status != READY) {
        return false;
    }

    SHELLEXECUTEINFOW info = { sizeof(info) };
    info.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_FLAG_NO_UI;
    info.hwnd = hWnd;
    info.lpFile = m_path.c_str();
    info.lpParameters = L"/SILENT /NORESTART /RELAUNCH=1";
    info.lpDirectory = m_folder.c_str();
    info.nShow = SW_SHOWNORMAL;
    if (!ShellExecuteExW(&info)) {
        return false;
    }

    // The player goes on if the user does not allow the installation. Then the file is deleted here
    if (info.hProcess) {
        try {
            std::thread([installer = shared_from_this(), hProcess = info.hProcess]() {
                WaitForSingleObject(hProcess, INFINITE);
                CloseHandle(hProcess);
            }).detach();
        } catch (const std::system_error&) {
            CloseHandle(info.hProcess);
        }
    }
    return true;
}
