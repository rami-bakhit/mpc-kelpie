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

#pragma once

#include <atomic>
#include <memory>
#include <string>

// The release named in kelpie-version.txt
struct KelpieRelease {
    std::string version;       // 2.8.7.120
    std::string tag;           // kelpie-2.8.7-1
    std::string installerHash; // SHA-256, lower case
};

namespace KelpieUpdater
{
    constexpr size_t MAX_VERSION_FILE_SIZE = 1024;

    // Accepts the same files as "contrib/kelpie-sign.py check": the format must be
    // exact and the signature must belong to one of the keys in KelpieUpdateKeys.h
    bool ReadVersionFile(const std::string& text, KelpieRelease& release);

    // True if this program was installed by the MPC-Kelpie installer, false for the portable version
    bool IsInstalled();
    std::wstring GetPortableURL(const KelpieRelease& release);

    // An installer that replaced the running player cannot be deleted by it
    void DeleteOldInstallers();
}

// Downloads the installer of a release on its own thread. The file is deleted
// when the last user of this object is gone.
class KelpieInstaller : public std::enable_shared_from_this<KelpieInstaller>
{
public:
    enum Status {
        DOWNLOADING,
        READY,
        DOWNLOAD_ERROR,
        VERIFY_ERROR
    };

    static std::shared_ptr<KelpieInstaller> StartDownload(const KelpieRelease& release);

    explicit KelpieInstaller(const KelpieRelease& release);
    ~KelpieInstaller();
    KelpieInstaller(const KelpieInstaller&) = delete;
    KelpieInstaller& operator=(const KelpieInstaller&) = delete;

    Status GetStatus() const { return m_status; }
    unsigned GetPercent() const { return m_percent; }
    void Cancel() { m_cancel = true; }

    // Only after READY. The installer closes the player and starts it again
    bool Run(HWND hWnd);

private:
    Status Download();
    bool DownloadFile();

    const KelpieRelease m_release;
    std::wstring m_folder;
    std::wstring m_path;
    HANDLE m_hFile = INVALID_HANDLE_VALUE;
    std::atomic<Status> m_status { DOWNLOADING };
    std::atomic<unsigned> m_percent { 0 };
    std::atomic<bool> m_cancel { false };
};
