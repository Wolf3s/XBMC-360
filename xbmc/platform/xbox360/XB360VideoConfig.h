#pragma once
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

#include "windowing/GraphicContext.h"
#include "settings/lib/ISettingsHandler.h"

#define XC_VIDEO_FLAGS 8

#define VIDEO_NORMAL 0
#define VIDEO_LETTERBOX 1
#define VIDEO_WIDESCREEN 2
#define FRAME_RATE_LEAVE_AS_IS  0
#define FRAME_RATE_CONVERT      1
#define FRAME_RATE_USE_PAL60    2

class XB360VideoConfig : public ISettingsHandler
{
public:
  XB360VideoConfig();
  ~XB360VideoConfig();

  virtual void OnSettingsLoaded();

  bool HasPAL() const;
  bool HasPAL60() const;
  bool HasNTSC() const;
  bool HasWidescreen() const;
  bool HasLetterbox() const;
  bool Has480p() const;
  bool Has720p() const;
  bool Has1080i() const;

  bool HasHDPack() const;
  std::string GetAVPack() const;

#ifdef TARGET_X360
  void GetModes(LPDIRECT3D9 pD3D);
#else
  void GetModes(LPDIRECT3D8 pD3D);
#endif
  RESOLUTION GetSafeMode() const;
  RESOLUTION GetBestMode() const;
  bool IsValidResolution(RESOLUTION res) const;
#ifdef TARGET_X360
  RESOLUTION GetInitialMode(LPDIRECT3D9 pD3D, D3DPRESENT_PARAMETERS *p3dParams);
#else
  RESOLUTION GetInitialMode(LPDIRECT3D8 pD3D, D3DPRESENT_PARAMETERS *p3dParams);
#endif
  void PrintInfo() const;

  void Set480p(bool bEnable);
  void Set720p(bool bEnable);
  void Set1080i(bool bEnable);

  void SetNormal();
  void SetLetterbox(bool bEnable);
  void SetWidescreen(bool bEnable);


  bool NeedsSave();
  void Save();

private:
  bool bHasPAL;
  bool bHasNTSC;
#ifdef TARGET_X360
  XVIDEO_MODE m_videoMode;
#endif
  DWORD m_dwVideoFlags;
};

extern XB360VideoConfig g_videoConfig;
