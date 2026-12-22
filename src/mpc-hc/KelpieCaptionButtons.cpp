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
#include "KelpieCaptionButtons.h"
#include <atomic>
#include <inspectable.h>
#include <roapi.h>
#include <winstring.h>

//the parts of the Windows App SDK that are used here, declared by hand so that the build does not need its NuGet package.
//The order of the methods and the ids come from the metadata of the package (Microsoft.UI.winmd, version 2.7.2)
namespace {
    struct WindowsUIColor {
        BYTE a, r, g, b;
    };

    struct MicrosoftUIWindowId {
        UINT64 value;
    };

    MIDL_INTERFACE("ab8e5d11-b0c1-5a21-95ae-f16bf3a37624")
    IColorReference : public IInspectable { //Windows.Foundation.IReference<Windows.UI.Color>
        virtual HRESULT STDMETHODCALLTYPE get_Value(WindowsUIColor* value) = 0;
    };

    MIDL_INTERFACE("5574efa2-c91c-5700-a363-539c71a7aaf4")
    IAppWindowTitleBar : public IInspectable {
        virtual HRESULT STDMETHODCALLTYPE get_BackgroundColor(IColorReference** value) = 0;
        virtual HRESULT STDMETHODCALLTYPE put_BackgroundColor(IColorReference* value) = 0;
        virtual HRESULT STDMETHODCALLTYPE get_ButtonBackgroundColor(IColorReference** value) = 0;
        virtual HRESULT STDMETHODCALLTYPE put_ButtonBackgroundColor(IColorReference* value) = 0;
        virtual HRESULT STDMETHODCALLTYPE get_ButtonForegroundColor(IColorReference** value) = 0;
        virtual HRESULT STDMETHODCALLTYPE put_ButtonForegroundColor(IColorReference* value) = 0;
        virtual HRESULT STDMETHODCALLTYPE get_ButtonHoverBackgroundColor(IColorReference** value) = 0;
        virtual HRESULT STDMETHODCALLTYPE put_ButtonHoverBackgroundColor(IColorReference* value) = 0;
        virtual HRESULT STDMETHODCALLTYPE get_ButtonHoverForegroundColor(IColorReference** value) = 0;
        virtual HRESULT STDMETHODCALLTYPE put_ButtonHoverForegroundColor(IColorReference* value) = 0;
        virtual HRESULT STDMETHODCALLTYPE get_ButtonInactiveBackgroundColor(IColorReference** value) = 0;
        virtual HRESULT STDMETHODCALLTYPE put_ButtonInactiveBackgroundColor(IColorReference* value) = 0;
        virtual HRESULT STDMETHODCALLTYPE get_ButtonInactiveForegroundColor(IColorReference** value) = 0;
        virtual HRESULT STDMETHODCALLTYPE put_ButtonInactiveForegroundColor(IColorReference* value) = 0;
        virtual HRESULT STDMETHODCALLTYPE get_ButtonPressedBackgroundColor(IColorReference** value) = 0;
        virtual HRESULT STDMETHODCALLTYPE put_ButtonPressedBackgroundColor(IColorReference* value) = 0;
        virtual HRESULT STDMETHODCALLTYPE get_ButtonPressedForegroundColor(IColorReference** value) = 0;
        virtual HRESULT STDMETHODCALLTYPE put_ButtonPressedForegroundColor(IColorReference* value) = 0;
        virtual HRESULT STDMETHODCALLTYPE get_ExtendsContentIntoTitleBar(boolean* value) = 0;
        virtual HRESULT STDMETHODCALLTYPE put_ExtendsContentIntoTitleBar(boolean value) = 0;
        virtual HRESULT STDMETHODCALLTYPE get_ForegroundColor(IColorReference** value) = 0;
        virtual HRESULT STDMETHODCALLTYPE put_ForegroundColor(IColorReference* value) = 0;
        virtual HRESULT STDMETHODCALLTYPE get_Height(INT32* value) = 0;
        virtual HRESULT STDMETHODCALLTYPE get_IconShowOptions(INT32* value) = 0;
        virtual HRESULT STDMETHODCALLTYPE put_IconShowOptions(INT32 value) = 0;
        virtual HRESULT STDMETHODCALLTYPE get_InactiveBackgroundColor(IColorReference** value) = 0;
        virtual HRESULT STDMETHODCALLTYPE put_InactiveBackgroundColor(IColorReference* value) = 0;
        virtual HRESULT STDMETHODCALLTYPE get_InactiveForegroundColor(IColorReference** value) = 0;
        virtual HRESULT STDMETHODCALLTYPE put_InactiveForegroundColor(IColorReference* value) = 0;
        //the rest is not used
    };

    MIDL_INTERFACE("cfa788b3-643b-5c5e-ad4e-321d48a82acd")
    IAppWindow : public IInspectable {
        virtual HRESULT STDMETHODCALLTYPE get_Id(MicrosoftUIWindowId* value) = 0;
        virtual HRESULT STDMETHODCALLTYPE get_IsShownInSwitchers(boolean* value) = 0;
        virtual HRESULT STDMETHODCALLTYPE put_IsShownInSwitchers(boolean value) = 0;
        virtual HRESULT STDMETHODCALLTYPE get_IsVisible(boolean* value) = 0;
        virtual HRESULT STDMETHODCALLTYPE get_OwnerWindowId(MicrosoftUIWindowId* value) = 0;
        virtual HRESULT STDMETHODCALLTYPE get_Position(POINT* value) = 0;
        virtual HRESULT STDMETHODCALLTYPE get_Presenter(IInspectable** value) = 0;
        virtual HRESULT STDMETHODCALLTYPE get_Size(SIZE* value) = 0;
        virtual HRESULT STDMETHODCALLTYPE get_Title(HSTRING* value) = 0;
        virtual HRESULT STDMETHODCALLTYPE put_Title(HSTRING value) = 0;
        virtual HRESULT STDMETHODCALLTYPE get_TitleBar(IAppWindowTitleBar** value) = 0;
        //the rest is not used
    };

    MIDL_INTERFACE("3c315c24-d540-5d72-b518-b226b83627cb")
    IAppWindowStatics : public IInspectable {
        virtual HRESULT STDMETHODCALLTYPE Create(IAppWindow** result) = 0;
        virtual HRESULT STDMETHODCALLTYPE CreateWithPresenter(IInspectable* presenter, IAppWindow** result) = 0;
        virtual HRESULT STDMETHODCALLTYPE CreateWithPresenterAndOwner(IInspectable* presenter, MicrosoftUIWindowId owner, IAppWindow** result) = 0;
        virtual HRESULT STDMETHODCALLTYPE GetFromWindowId(MicrosoftUIWindowId windowId, IAppWindow** result) = 0;
    };

    class CColorReference final : public IColorReference {
        std::atomic<ULONG> m_refs = 1;
        const WindowsUIColor m_color;

    public:
        explicit CColorReference(COLORREF color)
            : m_color{ 0xFF, GetRValue(color), GetGValue(color), GetBValue(color) } {}

        STDMETHODIMP QueryInterface(REFIID riid, void** ppv) override {
            if (!ppv) {
                return E_POINTER;
            }
            if (riid == __uuidof(IUnknown) || riid == __uuidof(IInspectable) || riid == __uuidof(IAgileObject) || riid == __uuidof(IColorReference)) {
                *ppv = static_cast<IColorReference*>(this);
                AddRef();
                return S_OK;
            }
            *ppv = nullptr;
            return E_NOINTERFACE;
        }
        STDMETHODIMP_(ULONG) AddRef() override {
            return ++m_refs;
        }
        STDMETHODIMP_(ULONG) Release() override {
            const ULONG refs = --m_refs;
            if (!refs) {
                delete this;
            }
            return refs;
        }
        STDMETHODIMP GetIids(ULONG* count, IID** iids) override {
            *count = 0;
            *iids = nullptr;
            return S_OK;
        }
        STDMETHODIMP GetRuntimeClassName(HSTRING* name) override {
            constexpr WCHAR className[] = L"Windows.Foundation.IReference`1<Windows.UI.Color>";
            return WindowsCreateString(className, _countof(className) - 1, name);
        }
        STDMETHODIMP GetTrustLevel(TrustLevel* level) override {
            *level = BaseTrust;
            return S_OK;
        }
        STDMETHODIMP get_Value(WindowsUIColor* value) override {
            *value = m_color;
            return S_OK;
        }
    };

    //from appmodel.h of Windows 11, which the target version of the project hides
    using PfnTryCreatePackageDependency = HRESULT(WINAPI*)(PSID user, PCWSTR packageFamilyName, UINT64 minVersion, int architectures, int lifetimeKind, PCWSTR lifetimeArtifact, int options, PWSTR* packageDependencyId);
    using PfnAddPackageDependency = HRESULT(WINAPI*)(PCWSTR packageDependencyId, INT32 rank, int options, void** context, PWSTR* packageFullName);
    using PfnGetWindowIdFromWindow = HRESULT(STDAPICALLTYPE*)(HWND hWnd, MicrosoftUIWindowId* windowId);

    //makes the installed Windows App Runtime available to this process, until the process ends
    HRESULT AddWindowsAppRuntime() {
        HMODULE hAppModel = LoadLibraryExW(L"api-ms-win-appmodel-runtime-l1-1-5.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        auto tryCreatePackageDependency = hAppModel ? (PfnTryCreatePackageDependency)GetProcAddress(hAppModel, "TryCreatePackageDependency") : nullptr;
        auto addPackageDependency = hAppModel ? (PfnAddPackageDependency)GetProcAddress(hAppModel, "AddPackageDependency") : nullptr;
        if (!tryCreatePackageDependency || !addPackageDependency) {
            return E_NOINTERFACE;
        }

        PWSTR id = nullptr;
        //any version for the architecture of the process, for the lifetime of the process
        HRESULT hr = tryCreatePackageDependency(nullptr, L"Microsoft.WindowsAppRuntime.2_8wekyb3d8bbwe", 0, 0, 0, nullptr, 0, &id);
        if (SUCCEEDED(hr)) {
            void* context = nullptr;
            PWSTR fullName = nullptr;
            hr = addPackageDependency(id, 0, 0, &context, &fullName);
            HeapFree(GetProcessHeap(), 0, fullName);
            HeapFree(GetProcessHeap(), 0, id);
        }
        return hr;
    }

    HRESULT GetTitleBar(HWND hWnd, IAppWindowTitleBar** titleBar) {
        static const HRESULT hrRuntime = AddWindowsAppRuntime();
        if (FAILED(hrRuntime)) {
            return hrRuntime;
        }

        constexpr WCHAR className[] = L"Microsoft.UI.Windowing.AppWindow";
        HSTRING_HEADER header;
        HSTRING name = nullptr;
        HRESULT hr = WindowsCreateStringReference(className, _countof(className) - 1, &header, &name);
        CComPtr<IAppWindowStatics> statics;
        if (SUCCEEDED(hr)) {
            hr = RoGetActivationFactory(name, __uuidof(IAppWindowStatics), (void**)&statics);
        }
        if (FAILED(hr)) {
            return hr;
        }

        //loaded together with the class above
        HMODULE hUdk = GetModuleHandleW(L"Microsoft.Internal.FrameworkUdk.dll");
        auto getWindowIdFromWindow = hUdk ? (PfnGetWindowIdFromWindow)GetProcAddress(hUdk, "Windowing_GetWindowIdFromWindow") : nullptr;
        if (!getWindowIdFromWindow) {
            return E_NOINTERFACE;
        }

        MicrosoftUIWindowId id = {};
        hr = getWindowIdFromWindow(hWnd, &id);
        CComPtr<IAppWindow> appWindow;
        if (SUCCEEDED(hr)) {
            hr = statics->GetFromWindowId(id, &appWindow);
        }
        if (SUCCEEDED(hr)) {
            hr = appWindow ? appWindow->get_TitleBar(titleBar) : E_HANDLE;
        }
        return SUCCEEDED(hr) && !*titleBar ? E_NOINTERFACE : hr;
    }

    //the Windows App SDK puts a default icon in title bars where Windows has none: dialogs without an own icon and floating panels
    bool HasCaptionIcon(HWND hWnd) {
        if (GetWindowLongPtrW(hWnd, GWL_EXSTYLE) & WS_EX_TOOLWINDOW) {
            return false;
        }
        WCHAR className[16] = {};
        GetClassNameW(hWnd, className, _countof(className));
        return wcscmp(className, L"#32770") || SendMessageW(hWnd, WM_GETICON, ICON_SMALL, 0) || SendMessageW(hWnd, WM_GETICON, ICON_BIG, 0);
    }

    CComPtr<IColorReference> MakeColor(const KelpieCaptionColors* colors, COLORREF KelpieCaptionColors::* member) {
        CComPtr<IColorReference> color;
        if (colors) {
            color.Attach(DEBUG_NEW CColorReference(colors->*member));
        }
        return color; //nullptr is the system colour
    }
}

void SetKelpieCaptionButtonColors(HWND hWnd, const KelpieCaptionColors* colors)
{
    static const WCHAR coloredProp[] = L"KelpieCaptionButtons";

    if (GetAncestor(hWnd, GA_ROOT) != hWnd || GetWindowThreadProcessId(hWnd, nullptr) != GetCurrentThreadId()) {
        return;
    }
    if (!colors && !GetPropW(hWnd, coloredProp)) {
        return; //never coloured, so the runtime is not loaded for the other styles
    }

    CComPtr<IAppWindowTitleBar> titleBar;
    HRESULT hr = GetTitleBar(hWnd, &titleBar);
    if (SUCCEEDED(hr)) {
        auto captionBG = MakeColor(colors, &KelpieCaptionColors::captionBG);
        auto captionFG = MakeColor(colors, &KelpieCaptionColors::captionFG);
        auto buttonInactiveFG = MakeColor(colors, &KelpieCaptionColors::buttonInactiveFG);
        auto buttonHoverBG = MakeColor(colors, &KelpieCaptionColors::buttonHoverBG);
        auto buttonPressedBG = MakeColor(colors, &KelpieCaptionColors::buttonPressedBG);

        //all of them: a colour that is left out would come from the accent colour of the user
        const HRESULT results[] = {
            titleBar->put_IconShowOptions(!colors || HasCaptionIcon(hWnd) ? 0 : 1), //show or hide the icon
            titleBar->put_BackgroundColor(captionBG),
            titleBar->put_ForegroundColor(captionFG),
            titleBar->put_InactiveBackgroundColor(captionBG),
            titleBar->put_InactiveForegroundColor(captionFG),
            titleBar->put_ButtonBackgroundColor(captionBG),
            titleBar->put_ButtonForegroundColor(captionFG),
            titleBar->put_ButtonInactiveBackgroundColor(captionBG),
            titleBar->put_ButtonInactiveForegroundColor(buttonInactiveFG),
            titleBar->put_ButtonHoverBackgroundColor(buttonHoverBG),
            titleBar->put_ButtonHoverForegroundColor(captionFG),
            titleBar->put_ButtonPressedBackgroundColor(buttonPressedBG),
            titleBar->put_ButtonPressedForegroundColor(captionFG),
        };
        for (HRESULT result : results) {
            if (FAILED(result)) {
                hr = result;
                break;
            }
        }
    }
    if (FAILED(hr)) {
        TRACE(_T("SetKelpieCaptionButtonColors: 0x%08x\n"), hr);
    }

    if (colors) {
        SetPropW(hWnd, coloredProp, (HANDLE)(UINT_PTR)(SUCCEEDED(hr) ? 1 : (DWORD)hr)); //1 or the error
    } else {
        RemovePropW(hWnd, coloredProp);
    }
}
