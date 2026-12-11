/*
 * Copyright (C) 2011-2026 MicroSIP (http://www.microsip.org)
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#include "stdafx.h"
#include "ThemeDialog.h"
#include "microsip.h"
#include "ButtonBottom.h"
#include "ButtonSafe.h"

#pragma comment(lib, "dwmapi.lib") 

#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif

//------------------------------------------------------------------------
// DarkTheme helpers
//------------------------------------------------------------------------
namespace DarkTheme {
    static bool s_dark = false;

    HBRUSH BgBrush()
    {
        static HBRUSH br = CreateSolidBrush(Bg);
        return br;
    }

    HBRUSH CtlBrush()
    {
        static HBRUSH br = CreateSolidBrush(Ctl);
        return br;
    }

    bool IsActive()
    {
        return s_dark;
    }

    void SetActive(bool dark)
    {
        s_dark = dark;
    }

    // List headers (Calls/Contacts): custom painted in dark mode
    static LRESULT CALLBACK HeaderProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR)
    {
        if (s_dark) {
            if (uMsg == WM_ERASEBKGND) {
                return TRUE;
            }
            if (uMsg == WM_PAINT) {
                PAINTSTRUCT ps;
                HDC hdc = ::BeginPaint(hWnd, &ps);
                RECT rcClient;
                ::GetClientRect(hWnd, &rcClient);
                ::FillRect(hdc, &rcClient, CtlBrush());
                HFONT hFont = (HFONT)::SendMessage(hWnd, WM_GETFONT, 0, 0);
                HFONT hOldFont = hFont ? (HFONT)::SelectObject(hdc, hFont) : NULL;
                ::SetBkMode(hdc, TRANSPARENT);
                ::SetTextColor(hdc, TextDim);
                HPEN hPen = ::CreatePen(PS_SOLID, 1, Border);
                HPEN hOldPen = (HPEN)::SelectObject(hdc, hPen);
                HBRUSH hArrow = ::CreateSolidBrush(TextDim);
                int count = Header_GetItemCount(hWnd);
                for (int i = 0; i < count; i++) {
                    RECT rc;
                    Header_GetItemRect(hWnd, i, &rc);
                    ::MoveToEx(hdc, rc.right - 1, rc.top + 3, NULL);
                    ::LineTo(hdc, rc.right - 1, rc.bottom - 3);
                    TCHAR text[256] = { 0 };
                    HDITEM hdi = { 0 };
                    hdi.mask = HDI_TEXT | HDI_FORMAT;
                    hdi.pszText = text;
                    hdi.cchTextMax = 255;
                    Header_GetItem(hWnd, i, &hdi);
                    RECT rcText = rc;
                    rcText.left += 6;
                    rcText.right -= 6;
                    if (hdi.fmt & (HDF_SORTUP | HDF_SORTDOWN)) {
                        // sort arrow centered at the top, like Windows does
                        int cx = (rc.left + rc.right) / 2;
                        int cy = rc.top + 3;
                        POINT pts[3];
                        if (hdi.fmt & HDF_SORTUP) {
                            pts[0] = { cx - 4, cy + 4 }; pts[1] = { cx + 4, cy + 4 }; pts[2] = { cx, cy };
                        }
                        else {
                            pts[0] = { cx - 4, cy }; pts[1] = { cx + 4, cy }; pts[2] = { cx, cy + 4 };
                        }
                        HBRUSH hOldBr = (HBRUSH)::SelectObject(hdc, hArrow);
                        HPEN hNull = (HPEN)::SelectObject(hdc, ::GetStockObject(NULL_PEN));
                        ::Polygon(hdc, pts, 3);
                        ::SelectObject(hdc, hNull);
                        ::SelectObject(hdc, hOldBr);
                    }
                    UINT fmt = DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX;
                    if (hdi.fmt & HDF_RIGHT) fmt |= DT_RIGHT;
                    else if (hdi.fmt & HDF_CENTER) fmt |= DT_CENTER;
                    else fmt |= DT_LEFT;
                    ::DrawText(hdc, text, -1, &rcText, fmt);
                }
                ::MoveToEx(hdc, rcClient.left, rcClient.bottom - 1, NULL);
                ::LineTo(hdc, rcClient.right, rcClient.bottom - 1);
                ::DeleteObject(hArrow);
                ::SelectObject(hdc, hOldPen);
                ::DeleteObject(hPen);
                if (hOldFont) {
                    ::SelectObject(hdc, hOldFont);
                }
                ::EndPaint(hWnd, &ps);
                return 0;
            }
        }
        return DefSubclassProc(hWnd, uMsg, wParam, lParam);
    }

    void ThemeListCtrl(CListCtrl* list, bool dark)
    {
        if (!list || !list->GetSafeHwnd()) {
            return;
        }
        if (dark) {
            list->SetBkColor(Ctl);
            list->SetTextBkColor(Ctl);
            list->SetTextColor(Text);
        }
        else {
            list->SetBkColor(GetSysColor(COLOR_WINDOW));
            list->SetTextBkColor(GetSysColor(COLOR_WINDOW));
            list->SetTextColor(GetSysColor(COLOR_WINDOWTEXT));
        }
        SetWindowTheme(list->GetSafeHwnd(), dark ? L"DarkMode_Explorer" : L"Explorer", NULL);
        CHeaderCtrl* header = list->GetHeaderCtrl();
        if (header && header->GetSafeHwnd()) {
            SetWindowSubclass(header->GetSafeHwnd(), HeaderProc, 1, 0);
            SetWindowTheme(header->GetSafeHwnd(), dark ? L"DarkMode_ItemsView" : L"Explorer", NULL);
            header->Invalidate();
        }
        list->Invalidate();
    }

    // Main window tabs (Dialer/Calls/Contacts): custom painted in dark mode
    static LRESULT CALLBACK TabProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR)
    {
        if (s_dark) {
            if (uMsg == WM_ERASEBKGND) {
                return TRUE;
            }
            if (uMsg == WM_PAINT) {
                PAINTSTRUCT ps;
                HDC hdcPaint = ::BeginPaint(hWnd, &ps);
                RECT rcClient;
                ::GetClientRect(hWnd, &rcClient);
                // double buffered to avoid flicker
                HDC hdc = ::CreateCompatibleDC(hdcPaint);
                HBITMAP bmp = ::CreateCompatibleBitmap(hdcPaint, rcClient.right, rcClient.bottom);
                HBITMAP oldBmp = (HBITMAP)::SelectObject(hdc, bmp);
                ::FillRect(hdc, &rcClient, BgBrush());
                HFONT hFont = (HFONT)::SendMessage(hWnd, WM_GETFONT, 0, 0);
                HFONT hOldFont = hFont ? (HFONT)::SelectObject(hdc, hFont) : NULL;
                ::SetBkMode(hdc, TRANSPARENT);
                int count = TabCtrl_GetItemCount(hWnd);
                int sel = TabCtrl_GetCurSel(hWnd);
                POINT pt;
                ::GetCursorPos(&pt);
                ::ScreenToClient(hWnd, &pt);
                HBRUSH hSel = ::CreateSolidBrush(Ctl);
                HBRUSH hHot = ::CreateSolidBrush(RGB(38, 38, 38));
                HBRUSH hAccent = ::CreateSolidBrush(Accent);
                for (int i = 0; i < count; i++) {
                    RECT rc;
                    TabCtrl_GetItemRect(hWnd, i, &rc);
                    bool selected = (i == sel);
                    bool hot = !selected && ::PtInRect(&rc, pt);
                    if (selected) {
                        ::FillRect(hdc, &rc, hSel);
                        RECT line = rc;
                        line.top = line.bottom - 2;
                        ::FillRect(hdc, &line, hAccent);
                    }
                    else if (hot) {
                        ::FillRect(hdc, &rc, hHot);
                    }
                    TCHAR text[128] = { 0 };
                    TCITEM tci = { 0 };
                    tci.mask = TCIF_TEXT;
                    tci.pszText = text;
                    tci.cchTextMax = 127;
                    TabCtrl_GetItem(hWnd, i, &tci);
                    ::SetTextColor(hdc, selected ? Text : TextDim);
                    ::DrawText(hdc, text, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                }
                ::DeleteObject(hSel);
                ::DeleteObject(hHot);
                ::DeleteObject(hAccent);
                if (hOldFont) {
                    ::SelectObject(hdc, hOldFont);
                }
                ::BitBlt(hdcPaint, 0, 0, rcClient.right, rcClient.bottom, hdc, 0, 0, SRCCOPY);
                ::SelectObject(hdc, oldBmp);
                ::DeleteObject(bmp);
                ::DeleteDC(hdc);
                ::EndPaint(hWnd, &ps);
                return 0;
            }
            if (uMsg == WM_MOUSEMOVE) {
                // hover effect
                TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hWnd, 0 };
                ::TrackMouseEvent(&tme);
                ::InvalidateRect(hWnd, NULL, FALSE);
            }
            if (uMsg == WM_MOUSELEAVE) {
                ::InvalidateRect(hWnd, NULL, FALSE);
            }
        }
        return DefSubclassProc(hWnd, uMsg, wParam, lParam);
    }

    void ThemeTabCtrl(CTabCtrl* tab)
    {
        if (tab && tab->GetSafeHwnd()) {
            SetWindowSubclass(tab->GetSafeHwnd(), TabProc, 1, 0);
            tab->Invalidate();
        }
    }
}

//------------------------------------------------------------------------

CThemeDialog::CThemeDialog(UINT nIDTemplate, CWnd* pParent /*=NULL*/)
    : CDialog(nIDTemplate, pParent)
{
}

BEGIN_MESSAGE_MAP(CThemeDialog, CDialog)
    //{{AFX_MSG_MAP(CThemeDialog)
    ON_WM_CTLCOLOR()
    ON_WM_SETTINGCHANGE()
    //}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL CThemeDialog::OnInitDialog()
{
    CDialog::OnInitDialog();

    ApplyTheme();

    return TRUE;  // return TRUE  unless you set the focus to a control
}

HBRUSH CThemeDialog::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
    if (m_bAllowDark) {
        if (m_nLastDark == 1) {
            // cached brushes (the original code created a new brush on every message)
            switch (nCtlColor)
            {
            case CTLCOLOR_EDIT:
                pDC->SetTextColor(DarkTheme::Text);
                pDC->SetBkColor(DarkTheme::Ctl);
                return DarkTheme::CtlBrush();
            case CTLCOLOR_LISTBOX:
                pDC->SetTextColor(DarkTheme::Text);
                pDC->SetBkColor(DarkTheme::Ctl);
                return DarkTheme::CtlBrush();
            case CTLCOLOR_STATIC:
                wchar_t cls[64];
                GetClassName(pWnd->m_hWnd, cls, 64);
                if (wcscmp(cls, L"SysLink") == 0) {
                    pDC->SetTextColor(RGB(77, 178, 255));
                }
                else if (wcscmp(cls, L"Edit") == 0) {
                    // read-only edit
                    pDC->SetTextColor(DarkTheme::TextDim);
                    pDC->SetBkColor(DarkTheme::Ctl);
                    return DarkTheme::CtlBrush();
                }
                else {
                    pDC->SetTextColor(DarkTheme::Text);
                }
                pDC->SetBkColor(DarkTheme::Bg);
                pDC->SetBkMode(TRANSPARENT);
                return DarkTheme::BgBrush();
            case CTLCOLOR_BTN:
                pDC->SetTextColor(DarkTheme::Text);
                pDC->SetBkColor(DarkTheme::Bg);
                pDC->SetBkMode(TRANSPARENT);
                return DarkTheme::BgBrush();
            case CTLCOLOR_DLG:
                return DarkTheme::BgBrush();
            }
        }
    }
    HBRUSH br = CDialog::OnCtlColor(pDC, pWnd, nCtlColor);
    return br;
}

void CThemeDialog::OnSettingChange(UINT uFlags, LPCTSTR lpszSection)
{
    if (lpszSection &&
        wcscmp(lpszSection, L"ImmersiveColorSet") == 0) {
        ApplyTheme();
    }
    CDialog::OnSettingChange(uFlags, lpszSection);
}

static void ThemeMfcButton(HWND hWnd, bool dark)
{
    CWnd* wnd = CWnd::FromHandlePermanent(hWnd);
    if (!wnd) {
        return;
    }
    if (CButtonBottom* b = DYNAMIC_DOWNCAST(CButtonBottom, wnd)) {
        b->SetDark(dark);
    }
    else if (CButtonSafe* b = DYNAMIC_DOWNCAST(CButtonSafe, wnd)) {
        b->SetDark(dark);
    }
}

void CThemeDialog::ApplyThemeToChildren()
{
    BOOL currentDark = m_nLastDark == 1;
    EnumChildWindows(GetSafeHwnd(), [](HWND hWnd, LPARAM lParam) {
        bool allowDark = lParam & (1 << 1);
        bool dark = lParam & 1;
        wchar_t cls[32]{};
        GetClassNameW(hWnd, cls, _countof(cls));
        if (wcscmp(cls, L"Button") == 0) {
            LONG_PTR style = GetWindowLongPtr(hWnd, GWL_STYLE);
            LONG_PTR type = style & BS_TYPEMASK;
            if ((type == BS_PUSHBUTTON
                || type == BS_DEFPUSHBUTTON
                || (allowDark && type == BS_OWNERDRAW)
                ) && (!(style & BS_ICON) || allowDark)
                ) {
                SetWindowTheme(hWnd, dark ? L"DarkMode_Explorer" : L"Explorer", nullptr);
            }
            if (allowDark) {
                if ((style & BS_PUSHLIKE) && (type == BS_CHECKBOX || type == BS_AUTOCHECKBOX)) {
                    // toggle buttons (mute, hold): drawn as regular buttons
                    SetWindowTheme(hWnd, dark ? L"DarkMode_Explorer" : L"Explorer", nullptr);
                }
                else if (type == BS_AUTOCHECKBOX || type == BS_AUTORADIOBUTTON) {
                    if (dark) {
                        SetWindowTheme(hWnd, L"wstr", L"wstr");
                    }
                    else {
                        SetWindowTheme(hWnd, L"Explorer", nullptr);
                    }
                }
                if (type == BS_OWNERDRAW) {
                    ThemeMfcButton(hWnd, dark);
                }
            }
        }
        else
            if (allowDark) {
                if (wcscmp(cls, L"ComboBox") == 0) {
                    SetWindowTheme(hWnd, dark ? L"DarkMode_CFD" : L"CFD", nullptr);
                }
                else if (wcscmp(cls, L"Edit") == 0 || wcscmp(cls, L"Static") == 0 || wcscmp(cls, L"ListBox") == 0) {
                    SetWindowTheme(hWnd, dark ? L"DarkMode_Explorer" : L"Explorer", nullptr);
                }
                else if (wcscmp(cls, L"SysLink") == 0) {
                    LITEM item = { 0 };
                    item.iLink = 0;
                    item.mask = LIF_ITEMINDEX | LIF_STATE;
                    item.state = LIS_DEFAULTCOLORS;
                    item.stateMask = LIS_DEFAULTCOLORS;
                    ::SendMessage(hWnd, LM_SETITEM, 0, (LPARAM)&item);
                }
            }
        return TRUE;
        }, m_bAllowDark << 1 | currentDark);
    Invalidate(TRUE);
}

void CThemeDialog::ApplyTheme()
{
    DWORD value = 1;
    DWORD size = sizeof(value);
    RegGetValueW(
        HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
        L"AppsUseLightTheme",
        RRF_RT_REG_DWORD,
        nullptr,
        &value, // 0 = Dark
        &size
    );
    BOOL currentDark = (value == 0);
    DarkTheme::SetActive(currentDark);
    if (m_nLastDark != (BYTE)currentDark) {
        m_nLastDark = currentDark;
        DwmSetWindowAttribute(
            m_hWnd,
            DWMWA_USE_IMMERSIVE_DARK_MODE,
            &currentDark,
            sizeof(currentDark)
        );
        ApplyThemeToChildren();
    }
}
