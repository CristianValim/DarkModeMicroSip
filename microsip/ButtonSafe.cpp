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
#include "ButtonSafe.h"   

// CButtonSafe   
IMPLEMENT_DYNAMIC(CButtonSafe, CMFCButton)

void CButtonSafe::SetDark(bool dark)
{
	if (m_bDark == dark) {
		return;
	}
	m_bDark = dark;
	m_bDontUseWinXPTheme = dark;
	m_nFlatStyle = dark ? CMFCButton::BUTTONSTYLE_NOBORDERS : CMFCButton::BUTTONSTYLE_3D;
	if (!dark) {
		m_clrFace = (COLORREF)-1;
		m_clrRegular = (COLORREF)-1;
	}
	if (GetSafeHwnd()) {
		Invalidate();
	}
}

void CButtonSafe::DrawItem(LPDRAWITEMSTRUCT lpDIS)
{
	if (lpDIS && lpDIS->hDC) {
		if (m_bDark) {
			// speed dial buttons in dark theme
			if ((m_bCheckButton && m_bChecked) || m_bPushed) {
				m_clrFace = RGB(0, 103, 192);
				m_clrRegular = RGB(255, 255, 255);
			}
			else {
				m_clrFace = m_bHover ? RGB(70, 70, 70) : RGB(55, 55, 55);
				m_clrRegular = RGB(240, 240, 240);
			}
		}
		CMFCButton::DrawItem(lpDIS);
	}
}
