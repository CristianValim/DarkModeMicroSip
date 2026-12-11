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


#pragma once

// Pause media playback (Spotify, browser, etc.) during calls.
// Uses the Windows "Global System Media Transport Controls" (Windows 10 1809+)
// only to READ whether something is playing; the play/pause itself is done with
// the standard media key, exactly like the user pressing it on the keyboard.

enum {
    MEDIA_QUERY_UNKNOWN = -1,
    MEDIA_QUERY_NOT_PLAYING = 0,
    MEDIA_QUERY_PLAYING = 1,
};

// Asks, on a worker thread, whether any media session is playing.
// When done, posts msg to hWnd with wParam = tag and lParam = MEDIA_QUERY_*.
void MediaQueryPlayingAsync(HWND hWnd, UINT msg, WPARAM tag);
