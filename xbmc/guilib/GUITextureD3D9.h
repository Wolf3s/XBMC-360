/*
 *  Copyright (C) 2005-2026
 *  This file is part of Kodi - https://kodi.tv
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSES/README.md for more information.
 */

#pragma once

#include "GUITexture.h"
#include "utils/ColorUtils.h"

class CGUITextureD3D9 : public CGUITexture
{
public:
  enum PixelShader { SOLID, TEXTURED, DIFFUSE, FONT, SHADER_COUNT };
  static bool AllocateShared(LPDIRECT3DDEVICE9 device);
  static void FreeShared();
  static void BindShader(PixelShader shader);

  static CGUITextureD3D9* CreateTexture(
      float posX, float posY, float width, float height, const CTextureInfo& texture);

  static void DrawQuad(const CRect& coords,
                       UTILS::COLOR::Color color,
                       CTexture* texture = NULL,
                       const CRect* texCoords = NULL);

  CGUITextureD3D9(float posX, float posY, float width, float height, const CTextureInfo& texture);
  virtual ~CGUITextureD3D9() {}

  virtual CGUITextureD3D9* Clone() const;

protected:
  virtual void Begin(UTILS::COLOR::Color color);
  virtual void Draw(float *x, float *y, float *z, const CRect &texture, const CRect &diffuse, int orientation);
  virtual void End();

private:
  CGUITextureD3D9(const CGUITextureD3D9& texture);

  UTILS::COLOR::Color m_col;
};

