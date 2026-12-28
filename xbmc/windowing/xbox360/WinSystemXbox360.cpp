/*
 *  Copyright (C) 2005-2026 Team Xodi
 *  This file is part of Xodi - https://xodi.tv
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSES/README.md for more information.
 */
 
#include "WinSystemXbox360.h"

#include "settings/DisplaySettings.h"
#include "windowing/GraphicContext.h"

boost::movelib::unique_ptr<CWinSystemBase> CWinSystemXbox360::CreateWinSystem()
{
  return boost::movelib::unique_ptr<CWinSystemBase>(new CWinSystemXbox360());
}

void CWinSystemXbox360::PresentRenderImpl(bool rendered)
{
  CD3DDeviceLock deviceLock(*m_gfxContext);
  m_pd3dDevice->Present(NULL, NULL, NULL, NULL);
}

bool CWinSystemXbox360::CreateNewWindow(const std::string& name, bool fullScreen, RESOLUTION_INFO& res)
{
  for (int i = 0; i <= RES_PAL60_16x9; ++i)
  {
    m_gfxContext->ResetScreenParameters(static_cast<RESOLUTION>(i));
    m_gfxContext->ResetOverscan(static_cast<RESOLUTION>(i), CDisplaySettings::GetInstance().GetResolutionInfo(static_cast<RESOLUTION>(i)).Overscan);
  }

  return true;
}
