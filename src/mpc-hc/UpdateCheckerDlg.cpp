/*
 * (C) 2012-2013, 2017 see Authors.txt
 *
 * This file is part of MPC-HC.
 *
 * MPC-HC is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 3 of the License, or
 * (at your option) any later version.
 *
 * MPC-HC is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */


#include <afxdialogex.h>
#include "stdafx.h"
#include "UpdateCheckerDlg.h"
#include "mpc-hc_config.h"

namespace
{
    constexpr UINT_PTR TIMER_DOWNLOAD = 1;
}

IMPLEMENT_DYNAMIC(UpdateCheckerDlg, CMPCThemeDialog)

UpdateCheckerDlg::UpdateCheckerDlg(Update_Status updateStatus, const Version& latestVersion, const KelpieRelease& latestRelease, CWnd* pParent /*=nullptr*/)
    : CMPCThemeDialog(UpdateCheckerDlg::IDD, pParent)
    , m_updateStatus(updateStatus)
    , m_latestVersion(latestVersion)
    , m_latestRelease(latestRelease)
    , m_canInstall(false)
{
    switch (updateStatus) {
        case UPDATER_UPDATE_AVAILABLE:
        case UPDATER_UPDATE_AVAILABLE_IGNORED:
            m_canInstall = KelpieUpdater::IsInstalled();
            m_downloadURL = KelpieUpdater::GetPortableURL(latestRelease).c_str();
            m_text.Format(m_canInstall ? IDS_NEW_UPDATE_INSTALL : IDS_NEW_UPDATE_AVAILABLE,
                          latestVersion.ToString().GetString(),
                          UpdateChecker::MPC_HC_VERSION.ToString().GetString());
            break;
        case UPDATER_LATEST_STABLE:
            m_text.LoadString(IDS_USING_LATEST_STABLE);
            break;
        case UPDATER_NEWER_VERSION:
            m_text.Format(IDS_USING_NEWER_VERSION,
                          UpdateChecker::MPC_HC_VERSION.ToString().GetString(),
                          latestVersion.ToString().GetString());
            break;
        case UPDATER_ERROR:
            m_text.LoadString(IDS_UPDATE_ERROR);
            break;
        case UPDATER_VERIFY_ERROR:
            m_text.LoadString(IDS_UPDATE_VERIFY_ERROR);
            break;
        default:
            ASSERT(0); // should never happen
    }
}

UpdateCheckerDlg::~UpdateCheckerDlg()
{
}

void UpdateCheckerDlg::DoDataExchange(CDataExchange* pDX)
{
    CMPCThemeDialog::DoDataExchange(pDX);
    DDX_Text(pDX, IDC_UPDATE_DLG_TEXT, m_text);
    DDX_Control(pDX, IDC_UPDATE_ICON, m_icon);
    DDX_Control(pDX, IDC_UPDATE_DL_BUTTON, m_dlButton);
    DDX_Control(pDX, IDC_UPDATE_LATER_BUTTON, m_laterButton);
    DDX_Control(pDX, IDC_UPDATE_IGNORE_BUTTON, m_ignoreButton);
    fulfillThemeReqs();
}


BEGIN_MESSAGE_MAP(UpdateCheckerDlg, CMPCThemeDialog)
    ON_WM_DESTROY()
    ON_WM_TIMER()
    ON_BN_CLICKED(IDC_UPDATE_DL_BUTTON, OnDownload)
    ON_BN_CLICKED(IDC_UPDATE_LATER_BUTTON, OnUpdateLater)
    ON_BN_CLICKED(IDC_UPDATE_IGNORE_BUTTON, OnIgnoreUpdate)
END_MESSAGE_MAP()

BOOL UpdateCheckerDlg::OnInitDialog()
{
    BOOL ret = __super::OnInitDialog();

    switch (m_updateStatus) {
        case UPDATER_UPDATE_AVAILABLE:
        case UPDATER_UPDATE_AVAILABLE_IGNORED:
            m_icon.SetIcon(LoadIcon(nullptr, IDI_QUESTION));
            if (m_canInstall) {
                m_dlButton.GetWindowText(m_downloadLabel);
                m_dlButton.SetWindowText(ResStr(IDS_UPDATE_INSTALL_NOW));
            }
            break;
        case UPDATER_LATEST_STABLE:
        case UPDATER_NEWER_VERSION:
        case UPDATER_ERROR:
        case UPDATER_VERIFY_ERROR:
            ShowCloseButton((m_updateStatus < 0) ? IDI_WARNING : IDI_INFORMATION);
            ret = FALSE; // Focus has been set explicitly
            break;
        default:
            ASSERT(0); // should never happen
    }

    // modeless with an enabled owner, so MFC no longer centers the dialog for us
    CenterWindow();

    return ret;
}

void UpdateCheckerDlg::OnDestroy()
{
    if (m_installer) {
        m_installer->Cancel();
        m_installer.reset();
    }

    __super::OnDestroy();
}

void UpdateCheckerDlg::OnDownload()
{
    if (!m_canInstall) {
        ShellExecute(nullptr, _T("open"), m_downloadURL, nullptr, nullptr, SW_SHOWNORMAL);

        DestroyWindow();
        return;
    }

    m_canInstall = false;
    m_installer = KelpieInstaller::StartDownload(m_latestRelease);

    m_laterButton.SetWindowText(ResStr(IDS_UPDATE_CLOSE));
    SetDefID(IDC_UPDATE_LATER_BUTTON);
    m_laterButton.SetFocus();
    m_dlButton.EnableWindow(FALSE);
    m_ignoreButton.ShowWindow(SW_HIDE);

    ShowDownloadProgress();
    SetTimer(TIMER_DOWNLOAD, 200, nullptr);
}

void UpdateCheckerDlg::OnTimer(UINT_PTR nIDEvent)
{
    if (nIDEvent != TIMER_DOWNLOAD || !m_installer) {
        __super::OnTimer(nIDEvent);
        return;
    }

    const KelpieInstaller::Status status = m_installer->GetStatus();
    if (status == KelpieInstaller::DOWNLOADING) {
        ShowDownloadProgress();
        return;
    }

    KillTimer(TIMER_DOWNLOAD);

    if (status == KelpieInstaller::READY) {
        ShowDownloadProgress();

        // the window can be closed while Windows starts the installer
        const std::shared_ptr<KelpieInstaller> installer = m_installer;
        const HWND hWnd = m_hWnd;
        const bool started = installer->Run(hWnd);
        if (!::IsWindow(hWnd)) {
            return;
        }
        if (started) {
            DestroyWindow();
            return;
        }
    }

    m_installer.reset();

    if (status == KelpieInstaller::VERIFY_ERROR) {
        m_updateStatus = UPDATER_VERIFY_ERROR;
        SetText(ResStr(IDS_UPDATE_VERIFY_ERROR));
        ShowCloseButton(IDI_WARNING);
        m_ignoreButton.SetFocus();
    } else {
        ShowDownloadError();
    }
}

void UpdateCheckerDlg::OnUpdateLater()
{
    DestroyWindow();
}

void UpdateCheckerDlg::OnIgnoreUpdate()
{
    if (m_updateStatus == UPDATER_UPDATE_AVAILABLE) {
        UpdateChecker::IgnoreLatestVersion(m_latestVersion);
    }

    DestroyWindow();
}

void UpdateCheckerDlg::SetText(const CString& text)
{
    if (text != m_text) {
        m_text = text;
        SetDlgItemText(IDC_UPDATE_DLG_TEXT, m_text);
    }
}

void UpdateCheckerDlg::ShowDownloadProgress()
{
    CString text;
    text.Format(IDS_UPDATE_DOWNLOADING, m_installer->GetPercent());
    SetText(text);
}

void UpdateCheckerDlg::ShowDownloadError()
{
    m_icon.SetIcon(LoadIcon(nullptr, IDI_WARNING));
    SetText(ResStr(IDS_UPDATE_DOWNLOAD_ERROR));

    // the button now opens the download page
    m_downloadURL = DOWNLOAD_URL;
    m_dlButton.SetWindowText(m_downloadLabel);
    m_dlButton.EnableWindow(TRUE);
}

void UpdateCheckerDlg::ShowCloseButton(LPCTSTR icon)
{
    m_icon.SetIcon(LoadIcon(nullptr, icon));
    m_dlButton.ShowWindow(SW_HIDE);
    m_laterButton.ShowWindow(SW_HIDE);
    m_ignoreButton.SetWindowText(ResStr(IDS_UPDATE_CLOSE));

    CRect buttonRect, windowRect;
    m_ignoreButton.GetWindowRect(&buttonRect);
    ScreenToClient(&buttonRect);
    // Reduce the button width
    buttonRect.left += 30;
    // Center the button
    GetWindowRect(&windowRect);
    buttonRect.MoveToX((windowRect.Width() - buttonRect.Width()) / 2);
    m_ignoreButton.MoveWindow(&buttonRect);
    m_ignoreButton.ShowWindow(SW_SHOW);

    // Change the default button
    SetDefID(IDC_UPDATE_IGNORE_BUTTON);
}

// modeless and owned by CMainFrame, so Enter, Escape and the close box destroy
// the window instead of ending a modal loop
void UpdateCheckerDlg::OnOK()
{
    DestroyWindow();
}

void UpdateCheckerDlg::OnCancel()
{
    DestroyWindow();
}
