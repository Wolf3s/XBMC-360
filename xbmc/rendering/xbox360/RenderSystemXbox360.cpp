/*
 *  Copyright (C) 2005-2026 Team Xodi
 *  This file is part of Xodi - https://xodi.tv
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSES/README.md for more information.
 */
 

#include "RenderSystemXbox360.h"

#include "ServiceBroker.h"
#include "Util.h"
#include "XBVideoConfig.h"
#include "utils/log.h"
#include "windowing/WinSystem.h"
#include "guilib/GUITextureD3D9.h"
#include "windowing/GraphicContext.h"

CRenderSystemXbox360::CRenderSystemXbox360() : CRenderSystemBase()
{
  ZeroMemory(&m_d3dpp, sizeof(m_d3dpp));
  m_d3dpp.BackBufferWidth = 720;
  m_d3dpp.BackBufferHeight = 576;
  m_d3dpp.BackBufferFormat = D3DFMT_LIN_X8R8G8B8;
  m_d3dpp.BackBufferCount = 1;
  m_d3dpp.AutoDepthStencilFormat = D3DFMT_D24S8;
  m_d3dpp.SwapEffect = D3DSWAPEFFECT_DISCARD;
  m_d3dpp.PresentationInterval = D3DPRESENT_INTERVAL_DEFAULT;

  m_pD3D = NULL;
  m_pd3dDevice = NULL;
  m_pBackBuffer = NULL;
}

CRenderSystemXbox360::~CRenderSystemXbox360() {}

bool CRenderSystemXbox360::InitRenderSystem()
{
  // Create the Direct3D object
  if ((m_pD3D = Direct3DCreate9(D3D_SDK_VERSION)) == NULL)
  {
    CLog::Log(LOGFATAL, "%s: Unable to create Direct3D!", __FUNCTION__);
    return false;
  }

  // List available video modes
  g_videoConfig.GetModes(m_pD3D);

  // Init the present parameters with values that are supported
  RESOLUTION initialResolution = g_videoConfig.GetInitialMode(m_pD3D, &m_d3dpp);

  // TODO: CGraphicsContext refactor (next two lines)
  CServiceBroker::GetWinSystem()->GetGfxContext().SetD3DParameters(&m_d3dpp);
  CServiceBroker::GetWinSystem()->GetGfxContext().SetVideoResolution(initialResolution, TRUE);

  if (FAILED(m_pD3D->CreateDevice(0, D3DDEVTYPE_HAL, NULL, D3DCREATE_HARDWARE_VERTEXPROCESSING, &m_d3dpp, &m_pd3dDevice)) ||
      !CGUITextureD3D9::AllocateShared(m_pd3dDevice))
  {
    CLog::Log(LOGFATAL, "%s: Could not create D3D device or GUI shaders", __FUNCTION__);
    SAFE_RELEASE(m_pd3dDevice);
    SAFE_RELEASE(m_pD3D);
    return false;
  }
  CServiceBroker::GetWinSystem()->GetGfxContext().SetD3DDevice(m_pd3dDevice);

  m_bRenderCreated = true;
  return true;
}

bool CRenderSystemXbox360::DestroyRenderSystem()
{
  if (m_bRenderCreated)
  {
    CGraphicContext& context = CServiceBroker::GetWinSystem()->GetGfxContext();
    context.SetD3DDevice(NULL);
    context.SetD3DParameters(NULL);
    m_pd3dDevice->AcquireThreadOwnership();
    CGUITextureD3D9::FreeShared();
    SAFE_RELEASE(m_pd3dDevice);
    SAFE_RELEASE(m_pD3D);
    m_bRenderCreated = false;
  }
  return true;
}

bool CRenderSystemXbox360::BeginRender()
{
  if (!m_bRenderCreated)
    return false;

  CGraphicContext& context = CServiceBroker::GetWinSystem()->GetGfxContext();
  context.TLock();
  m_pd3dDevice->BeginScene();
  context.ApplyStateBlock();

  return true;
}

bool CRenderSystemXbox360::EndRender()
{
  if (!m_bRenderCreated)
    return false;

  m_pd3dDevice->EndScene();
  CServiceBroker::GetWinSystem()->GetGfxContext().TUnlock();

  return true;
}

void CRenderSystemXbox360::PresentRender(bool rendered, bool videoLayer)
{
  if (m_bRenderCreated)
    PresentRenderImpl(rendered);
}
