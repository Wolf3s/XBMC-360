/*
 *  Copyright (C) 2005-2026 Team Xodi
 *  This file is part of Xodi - https://xodi.tv
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSES/README.md for more information.
 */
 
#pragma once

#include "rendering/xbox360/RenderSystemXbox360.h"
#include "windowing/WinSystem.h"

class CWinSystemXbox360 : public CWinSystemBase, public CRenderSystemXbox360
{
public:
  CWinSystemXbox360() {};
  virtual ~CWinSystemXbox360() {};

  static boost::movelib::unique_ptr<CWinSystemBase> CreateWinSystem();

  // Implementation of CWinSystemBase
  virtual CRenderSystemBase *GetRenderSystem() { return this; }
  virtual bool CreateNewWindow(const std::string& name, bool fullScreen, RESOLUTION_INFO& res);

protected:
  // Implementation of CRenderSystemXbox
  virtual void PresentRenderImpl(bool rendered);
};
