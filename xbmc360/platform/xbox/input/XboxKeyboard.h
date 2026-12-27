#ifndef XBOXKEYBOARD_H
#define XBOXKEYBOARD_H

/*
 *      Copyright (C) 2005-2013 Team XBMC
 *      http://xbmc.org
 *
 *  This Program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2, or (at your option)
 *  any later version.
 *
 *  This Program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with XBMC; see the file COPYING.  If not, see
 *  <http://www.gnu.org/licenses/>.
 *
 */

#ifdef TARGET_X360
#include <xtl.h>
#else
#define DEBUG_KEYBOARD
#include <xkbd.h>
#endif

class CLowLevelKeyboard
{
public:
  CLowLevelKeyboard();
  ~CLowLevelKeyboard();

  void Initialize(HWND hWnd);

  void Update();
  bool GetShift() { return m_bShift;};
  bool GetCtrl() { return m_bCtrl;};
  bool GetAlt() { return m_bAlt;};
  bool GetRAlt() { return m_bRAlt;};
  char GetAscii() { return m_cAscii;};
#ifdef TARGET_X360
  WCHAR GetUnicode() { return m_unicode; }
#else
  WCHAR GetUnicode() { return GetAscii();}; // FIXME HELPME is there any unicode feature available?
#endif
  BYTE GetKey() { return m_VKey;};
  bool KeyHeld() const { return false; };

private:
#ifdef TARGET_X360
  WCHAR m_unicode;
#else
  // variables for mouse state
  XINPUT_STATE m_KeyboardState[4*2];     // one for each port
  HANDLE m_hKeyboardDevice[4*2];    // handle to each device
  DWORD m_dwKeyboardPort;      // mask of ports that currently hold a keyboard
  XINPUT_DEBUG_KEYSTROKE m_CurrentKeyStroke;
#endif

  bool m_bShift;
  bool m_bCtrl;
  bool m_bAlt;
  bool m_bRAlt;
  char m_cAscii;
  BYTE m_VKey;

  bool m_bInitialized;
  bool m_bKeyDown;
};

#endif

