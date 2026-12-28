/*
 *  Copyright (C) 2005-2026 Team Xodi
 *  This file is part of Xodi - https://xodi.tv
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSES/README.md for more information.
 */
 
#pragma once

#include "rendering/RenderSystem.h"

#include <xtl.h>
#include <xgraphics.h>
#include <d3d9.h>
#include <d3dx9.h>

class CRenderSystemXbox360 : public CRenderSystemBase
{
public:
  CRenderSystemXbox360();
  virtual ~CRenderSystemXbox360();
  virtual bool InitRenderSystem();
  virtual bool DestroyRenderSystem();

  virtual bool BeginRender();
  virtual bool EndRender();
  virtual void PresentRender(bool rendered, bool videoLayer);

protected:
  virtual void PresentRenderImpl(bool rendered) = 0;

  D3DPRESENT_PARAMETERS m_d3dpp;
  LPDIRECT3D9 m_pD3D;
  LPDIRECT3DDEVICE9 m_pd3dDevice;
  LPDIRECT3DSURFACE9 m_pBackBuffer;
};
