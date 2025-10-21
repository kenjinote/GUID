#include <windows.h>
#include <objbase.h>
#include <string>
#include "resource.h"

#pragma comment(lib, "ole32.lib")

#define IDC_GUID_EDIT 101

std::wstring GenerateGuidString()
{
    GUID guid;
    CoCreateGuid(&guid);
    wchar_t buffer[64];
    StringFromGUID2(guid, buffer, 64);
    return std::wstring(buffer);
}

void CopyToClipboard(HWND hwnd, const std::wstring& text)
{
    if (OpenClipboard(hwnd))
    {
        EmptyClipboard();
        size_t size = (text.size() + 1) * sizeof(wchar_t);
        HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, size);
        memcpy(GlobalLock(hMem), text.c_str(), size);
        GlobalUnlock(hMem);
        SetClipboardData(CF_UNICODETEXT, hMem);
        CloseClipboard();
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    static HWND hEdit, hGenBtn, hCopyBtn;
    static HFONT hFont;
    static int baseDPI = 96;

    auto Scale = [&](int value) {
        UINT dpi = GetDpiForWindow(hwnd);
        return MulDiv(value, dpi, baseDPI);
        };

    switch (msg)
    {
    case WM_CREATE:
    {
        SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
        UINT dpi = GetDpiForWindow(hwnd);
        baseDPI = 96;

        int fontSize = MulDiv(28, dpi, baseDPI);
        hFont = CreateFontW(
            fontSize, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, VARIABLE_PITCH, L"Segoe UI");

        hEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
            Scale(20), Scale(20), Scale(500), Scale(50),
            hwnd, (HMENU)IDC_GUID_EDIT, GetModuleHandleW(NULL), NULL);
        SendMessageW(hEdit, WM_SETFONT, (WPARAM)hFont, TRUE);

        // ボタン幅を 1.5倍 (100 → 150)
        WCHAR szText[256];
        LoadStringW(0, IDS_STRING103, szText, _countof(szText));
        hGenBtn = CreateWindowW(L"BUTTON", szText,
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            Scale(20), Scale(90), Scale(150), Scale(40),
            hwnd, (HMENU)IDC_GEN_BTN, GetModuleHandleW(NULL), NULL);
        SendMessageW(hGenBtn, WM_SETFONT, (WPARAM)hFont, TRUE);

        LoadStringW(0, IDS_STRING104, szText, _countof(szText));
        hCopyBtn = CreateWindowW(L"BUTTON", szText,
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            Scale(190), Scale(90), Scale(150), Scale(40),
            hwnd, (HMENU)IDC_COPY_BTN, GetModuleHandleW(NULL), NULL);
        SendMessageW(hCopyBtn, WM_SETFONT, (WPARAM)hFont, TRUE);

        std::wstring guid = GenerateGuidString();
        SetWindowTextW(hEdit, guid.c_str());
    }
    break;

    case WM_DPICHANGED:
    {
        UINT newDpi = HIWORD(wParam);
        RECT* const prcNewWindow = (RECT*)lParam;
        SetWindowPos(hwnd,
            NULL,
            prcNewWindow->left,
            prcNewWindow->top,
            prcNewWindow->right - prcNewWindow->left,
            prcNewWindow->bottom - prcNewWindow->top,
            SWP_NOZORDER | SWP_NOACTIVATE);

        if (hFont) DeleteObject(hFont);
        int fontSize = MulDiv(28, newDpi, baseDPI);
        hFont = CreateFontW(
            fontSize, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, VARIABLE_PITCH, L"Segoe UI");

        SendMessageW(hEdit, WM_SETFONT, (WPARAM)hFont, TRUE);
        SendMessageW(hGenBtn, WM_SETFONT, (WPARAM)hFont, TRUE);
        SendMessageW(hCopyBtn, WM_SETFONT, (WPARAM)hFont, TRUE);

        UINT dpi = GetDpiForWindow(hwnd);
        SetWindowPos(hEdit, NULL, MulDiv(20, dpi, baseDPI), MulDiv(20, dpi, baseDPI),
            MulDiv(500, dpi, baseDPI), MulDiv(50, dpi, baseDPI), SWP_NOZORDER | SWP_NOACTIVATE);

        // DPI変更時もボタン幅を 1.5倍（150）
        SetWindowPos(hGenBtn, NULL, MulDiv(20, dpi, baseDPI), MulDiv(90, dpi, baseDPI),
            MulDiv(150, dpi, baseDPI), MulDiv(40, dpi, baseDPI), SWP_NOZORDER | SWP_NOACTIVATE);
        SetWindowPos(hCopyBtn, NULL, MulDiv(190, dpi, baseDPI), MulDiv(90, dpi, baseDPI),
            MulDiv(150, dpi, baseDPI), MulDiv(40, dpi, baseDPI), SWP_NOZORDER | SWP_NOACTIVATE);
    }
    break;

	case WM_SETFOCUS:
		SetFocus(hEdit);
		SendMessageW(hEdit, EM_SETSEL, 0, -1);
		break;

    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case IDC_GEN_BTN:
        {
            std::wstring guid = GenerateGuidString();
            SetWindowTextW(hEdit, guid.c_str());
            SetFocus(hEdit);
            SendMessageW(hEdit, EM_SETSEL, 0, -1);
        }
        break;
        case IDC_COPY_BTN:
        {
            wchar_t buffer[128];
            GetWindowTextW(hEdit, buffer, 128);
            CopyToClipboard(hwnd, buffer);
        }
        break;
        }
        break;

    case WM_DESTROY:
        if (hFont) DeleteObject(hFont);
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int nCmdShow)
{
    // 英語バージョンで起動
	//SetThreadUILanguage(MAKELANGID(LANG_ENGLISH, SUBLANG_NEUTRAL));

    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    const wchar_t CLASS_NAME[] = L"GuidGenerator";
    WNDCLASSW wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	wc.hIcon = LoadIconW(hInst, MAKEINTRESOURCE(IDI_ICON1));

    RegisterClassW(&wc);

	WCHAR szTitle[256];
	LoadStringW(0, IDS_STRING102, szTitle, _countof(szTitle));
    HWND hwnd = CreateWindowExW(
        0, CLASS_NAME, szTitle,
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 600, 200,
        NULL, NULL, hInst, NULL);

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    HACCEL hAccel = LoadAccelerators(hInst, MAKEINTRESOURCE(IDR_ACCELERATOR1));
    while (GetMessage(&msg, 0, 0, 0))
    {
        if (!TranslateAccelerator(hwnd, hAccel, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
    return (int)msg.wParam;
}
