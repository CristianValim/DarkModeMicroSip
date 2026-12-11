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


// Compiled without the precompiled header and with C++17 (C++/WinRT).
#include <windows.h>
#include <thread>
#ifdef GetCurrentTime
#undef GetCurrentTime
#endif
#include <winrt/base.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Media.Control.h>
#include "MediaControl.h"

#pragma comment(lib, "runtimeobject.lib")

using namespace winrt::Windows::Media::Control;

// The WinRT DLLs are delay-loaded (Windows 7 does not have them), so check they
// exist before touching any WinRT code. On Windows 10 builds older than 1809 the
// media session manager class is missing: that just throws and is caught below.
static bool IsWinRtAvailable()
{
    static int available = -1;
    if (available == -1) {
        HMODULE h1 = LoadLibraryExW(L"api-ms-win-core-winrt-l1-1-0.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
        HMODULE h2 = LoadLibraryExW(L"api-ms-win-core-winrt-error-l1-1-1.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
        available = (h1 && h2) ? 1 : 0;
    }
    return available == 1;
}

static int QueryPlaying()
{
    if (!IsWinRtAvailable()) {
        return MEDIA_QUERY_UNKNOWN;
    }
    try {
        winrt::init_apartment(winrt::apartment_type::multi_threaded);
    }
    catch (...) {
    }
    int result = MEDIA_QUERY_UNKNOWN;
    try {
        auto op = GlobalSystemMediaTransportControlsSessionManager::RequestAsync();
        if (op.wait_for(std::chrono::seconds(3)) == winrt::Windows::Foundation::AsyncStatus::Completed) {
            auto manager = op.GetResults();
            result = MEDIA_QUERY_NOT_PLAYING;
            for (auto const& session : manager.GetSessions()) {
                if (session.GetPlaybackInfo().PlaybackStatus() == GlobalSystemMediaTransportControlsSessionPlaybackStatus::Playing) {
                    result = MEDIA_QUERY_PLAYING;
                    break;
                }
            }
        }
    }
    catch (...) {
        result = MEDIA_QUERY_UNKNOWN;
    }
    winrt::uninit_apartment();
    return result;
}

void MediaQueryPlayingAsync(HWND hWnd, UINT msg, WPARAM tag)
{
    try {
        std::thread([hWnd, msg, tag]() {
            int result = QueryPlaying();
            ::PostMessage(hWnd, msg, tag, (LPARAM)result);
        }).detach();
    }
    catch (...) {
        ::PostMessage(hWnd, msg, tag, (LPARAM)MEDIA_QUERY_UNKNOWN);
    }
}
