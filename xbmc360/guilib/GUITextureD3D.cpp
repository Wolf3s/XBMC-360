/*
 *  Copyright (C) 2005-2026
 *  This file is part of Kodi - https://kodi.tv
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSES/README.md for more information.
 */

#include "include.h"
#include "GUITextureD3D.h"

#include "ServiceBroker.h"
#include "Texture.h"
#include "windowing/GraphicContext.h"

#ifdef TARGET_X360
namespace
{
IDirect3DVertexDeclaration9* vertexDecl;
IDirect3DVertexShader9* vertexShader;
IDirect3DPixelShader9* pixelShaders[CGUITextureD3D::SHADER_COUNT];
}

bool CGUITextureD3D::AllocateShared(LPDIRECT3DDEVICE9 device)
{
  static const D3DVERTEXELEMENT9 elements[] =
  {
    { 0,  0, D3DDECLTYPE_FLOAT3,   D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
    { 0, 12, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR,    0 },
    { 0, 16, D3DDECLTYPE_FLOAT2,   D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
    { 0, 24, D3DDECLTYPE_FLOAT2,   D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 1 },
    D3DDECL_END()
  };
  if (FAILED(device->CreateVertexDeclaration(elements, &vertexDecl)))
    return false;

  static const char source[] =
    "float4x4 wvp : register(c0);"
    "sampler2D image : register(s0);"
    "sampler2D overlay : register(s1);"
    "struct Vertex { float4 p : POSITION; float4 color : COLOR0;"
    "                float2 uv : TEXCOORD0; float2 uv2 : TEXCOORD1; };"
    "Vertex Vert(Vertex v) { v.p = mul(wvp, v.p); return v; }"
    "float4 Solid(float4 color : COLOR0) : COLOR { return color; }"
    "float4 Textured(float4 color : COLOR0, float2 uv : TEXCOORD0) : COLOR"
    "{ return color * tex2D(image, uv); }"
    "float4 Diffuse(float4 color : COLOR0, float2 uv : TEXCOORD0, float2 uv2 : TEXCOORD1) : COLOR"
    "{ return color * tex2D(image, uv) * tex2D(overlay, uv2); }"
    "float4 Font(float4 color : COLOR0, float2 uv : TEXCOORD0) : COLOR"
    "{ return float4(color.rgb, color.a * tex2D(image, uv).a); }";

  static const char* entries[] = { "Solid", "Textured", "Diffuse", "Font", "Vert" };
  for (int i = 0; i <= SHADER_COUNT; ++i)
  {
    ID3DXBuffer* code = NULL;
    ID3DXBuffer* errors = NULL;
    HRESULT hr = D3DXCompileShader(source, sizeof(source) - 1, NULL, NULL, entries[i],
                                   i == SHADER_COUNT ? "vs_2_0" : "ps_2_0", 0, &code, &errors, NULL);
    if (SUCCEEDED(hr))
    {
      const DWORD* shader = static_cast<const DWORD*>(code->GetBufferPointer());
      hr = i == SHADER_COUNT ? device->CreateVertexShader(shader, &vertexShader)
                             : device->CreatePixelShader(shader, &pixelShaders[i]);
    }
    SAFE_RELEASE(code);
    if (FAILED(hr))
    {
      CLog::Log(LOGERROR, "Failed to create GUI shader %s: %s", entries[i],
                errors ? static_cast<const char*>(errors->GetBufferPointer()) : "");
      SAFE_RELEASE(errors);
      FreeShared();
      return false;
    }
    SAFE_RELEASE(errors);
  }
  return true;
}

void CGUITextureD3D::FreeShared()
{
  for (int i = 0; i < SHADER_COUNT; ++i)
    SAFE_RELEASE(pixelShaders[i]);
  SAFE_RELEASE(vertexShader);
  SAFE_RELEASE(vertexDecl);
}

void CGUITextureD3D::BindShader(PixelShader shader)
{
  CGraphicContext& context = CServiceBroker::GetWinSystem()->GetGfxContext();
  LPDIRECT3DDEVICE9 device = context.Get3DDevice();
  device->SetVertexDeclaration(vertexDecl);
  device->SetVertexShader(vertexShader);
  device->SetVertexShaderConstantF(0, reinterpret_cast<const float*>(&context.GetFinalMatrix()), 4);
  device->SetPixelShader(pixelShaders[shader]);
}
#endif

CGUITexture* CGUITextureD3D::CreateTexture(
    float posX, float posY, float width, float height, const CTextureInfo& texture)
{
  return new CGUITextureD3D(posX, posY, width, height, texture);
}

CGUITextureD3D::CGUITextureD3D(
    float posX, float posY, float width, float height, const CTextureInfo& texture)
  : CGUITexture(posX, posY, width, height, texture)
{
}

CGUITextureD3D::CGUITextureD3D(const CGUITextureD3D& texture)
  : CGUITexture(texture)
{
}

CGUITextureD3D* CGUITextureD3D::Clone() const
{
  return new CGUITextureD3D(*this);
}

void CGUITextureD3D::Begin(UTILS::COLOR::Color color)
{
  const boost::shared_ptr<CTexture>& texture = m_texture.m_textures[m_currentFrame];
  LPDIRECT3DDEVICE8 p3DDevice = CServiceBroker::GetWinSystem()->GetGfxContext().Get3DDevice();

#ifdef TARGET_X360
  p3DDevice->SetTexture(0, texture->GetTextureObject());
  if (m_diffuse.size())
    p3DDevice->SetTexture(1, m_diffuse.m_textures[0]->GetTextureObject());
  BindShader(m_diffuse.size() ? DIFFUSE : TEXTURED);
#else
  // Set state to render the image
#ifdef HAS_XBOX_D3D
  if (!m_texture.m_texCoordsArePixels)
  {
    if (texture->GetPaletteObject())
      p3DDevice->SetPalette( 0, texture->GetPaletteObject());
    else
    { // for image formats which are made of multiple textures (ex. GIFs), palette is stored in first texture
      p3DDevice->SetPalette( 0, m_texture.m_textures[0]->GetPaletteObject());
    }
  }
  if (m_diffuse.size())
    p3DDevice->SetPalette( 1, m_diffuse.m_textures[0]->GetPaletteObject());
#endif
  p3DDevice->SetTexture( 0, texture->GetTextureObject() );
  p3DDevice->SetTextureStageState( 0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR );
  p3DDevice->SetTextureStageState( 0, D3DTSS_MINFILTER, D3DTEXF_LINEAR );
  p3DDevice->SetTextureStageState( 0, D3DTSS_COLOROP, D3DTOP_MODULATE );
  p3DDevice->SetTextureStageState( 0, D3DTSS_COLORARG1, D3DTA_TEXTURE );
  p3DDevice->SetTextureStageState( 0, D3DTSS_COLORARG2, D3DTA_DIFFUSE );
  p3DDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP, D3DTOP_MODULATE );
  p3DDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE );
  p3DDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE );
  p3DDevice->SetTextureStageState( 0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP );
  p3DDevice->SetTextureStageState( 0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP );
  if (m_diffuse.size())
  {
    p3DDevice->SetTexture( 1, m_diffuse.m_textures[0]->GetTextureObject() );
    p3DDevice->SetTextureStageState( 1, D3DTSS_MAGFILTER, D3DTEXF_LINEAR );
    p3DDevice->SetTextureStageState( 1, D3DTSS_MINFILTER, D3DTEXF_LINEAR );
    p3DDevice->SetTextureStageState( 1, D3DTSS_COLORARG1, D3DTA_TEXTURE );
    p3DDevice->SetTextureStageState( 1, D3DTSS_COLORARG2, D3DTA_CURRENT );
    p3DDevice->SetTextureStageState( 1, D3DTSS_COLOROP, D3DTOP_MODULATE );
    p3DDevice->SetTextureStageState( 1, D3DTSS_ALPHAARG1, D3DTA_TEXTURE );
    p3DDevice->SetTextureStageState( 1, D3DTSS_ALPHAARG2, D3DTA_CURRENT );
    p3DDevice->SetTextureStageState( 1, D3DTSS_ALPHAOP, D3DTOP_MODULATE );
    p3DDevice->SetTextureStageState( 1, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP );
    p3DDevice->SetTextureStageState( 1, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP );
  }

  p3DDevice->SetRenderState( D3DRS_ALPHATESTENABLE, TRUE );
  p3DDevice->SetRenderState( D3DRS_ALPHAREF, 0 );
  p3DDevice->SetRenderState( D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL );
  p3DDevice->SetRenderState( D3DRS_ZENABLE, FALSE );
  p3DDevice->SetRenderState( D3DRS_FOGENABLE, FALSE );
  p3DDevice->SetRenderState( D3DRS_FOGTABLEMODE, D3DFOG_NONE );
  p3DDevice->SetRenderState( D3DRS_FILLMODE, D3DFILL_SOLID );
  p3DDevice->SetRenderState( D3DRS_CULLMODE, D3DCULL_NONE );
  p3DDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, TRUE );
  p3DDevice->SetRenderState( D3DRS_SRCBLEND, D3DBLEND_SRCALPHA );
  p3DDevice->SetRenderState( D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA );
  p3DDevice->SetRenderState( D3DRS_LIGHTING, FALSE);
#ifdef HAS_XBOX_D3D
  p3DDevice->SetRenderState( D3DRS_YUVENABLE, FALSE);
#endif
  p3DDevice->SetVertexShader( D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX2 );
#endif
  m_col = color;
}

void CGUITextureD3D::End()
{
  LPDIRECT3DDEVICE8 p3DDevice = CServiceBroker::GetWinSystem()->GetGfxContext().Get3DDevice();
#if defined(HAS_XBOX_D3D) && !defined(TARGET_X360)
  if (CServiceBroker::GetWinSystem()->GetGfxContext().RectIsAngled(m_vertex.x1, m_vertex.y1, m_vertex.x2, m_vertex.y2))
  {
    p3DDevice->SetRenderState( D3DRS_MULTISAMPLEANTIALIAS, FALSE );
    p3DDevice->SetRenderState( D3DRS_EDGEANTIALIAS, TRUE );
    p3DDevice->SetRenderState( D3DRS_FILLMODE, D3DFILL_WIREFRAME );
    float u = m_frameWidth, v = m_frameHeight;
    if (!m_texture.m_texCoordsArePixels)
    {
      u *= m_texCoordsScaleU;
      v *= m_texCoordsScaleV;
    }
    Render(m_vertex.x1, m_vertex.y1, m_vertex.x2, m_vertex.y2, 0, 0, u, v, u, v);
    p3DDevice->SetRenderState( D3DRS_MULTISAMPLEANTIALIAS, TRUE );
    p3DDevice->SetRenderState( D3DRS_EDGEANTIALIAS, FALSE );
    p3DDevice->SetRenderState( D3DRS_FILLMODE, D3DFILL_SOLID );
  }
  p3DDevice->SetPalette( 0, NULL);
  if (m_diffuse.size())
    p3DDevice->SetPalette( 1, NULL);
#endif
  // unset the texture and palette or the texture caching crashes because the runtime still has a reference
  p3DDevice->SetTexture( 0, NULL );
  if (m_diffuse.size())
    p3DDevice->SetTexture( 1, NULL );
}

void CGUITextureD3D::Draw(float *x, float *y, float *z, const CRect &texture, const CRect &diffuse, int orientation)
{
  struct CUSTOMVERTEX {
      FLOAT x, y, z;
      DWORD color;
      FLOAT tu, tv;   // Texture coordinates
      FLOAT tu2, tv2;
  };

  // D3D aligns to half pixel boundaries
  for (int i = 0; i < 4; i++)
  {
    x[i] -= 0.5f;
    y[i] -= 0.5f;
  };

  CUSTOMVERTEX verts[4];
  verts[0].x = x[0]; verts[0].y = y[0]; verts[0].z = z[0];
  verts[0].tu = texture.x1;   verts[0].tv = texture.y1;
  verts[0].tu2 = diffuse.x1;  verts[0].tv2 = diffuse.y1;
  verts[0].color = m_col;

  verts[1].x = x[1]; verts[1].y = y[1]; verts[1].z = z[1];
  if (orientation & 4)
  {
    verts[1].tu = texture.x1;
    verts[1].tv = texture.y2;
  }
  else
  {
    verts[1].tu = texture.x2;
    verts[1].tv = texture.y1;
  }
  if (m_info.orientation & 4)
  {
    verts[1].tu2 = diffuse.x1;
    verts[1].tv2 = diffuse.y2;
  }
  else
  {
    verts[1].tu2 = diffuse.x2;
    verts[1].tv2 = diffuse.y1;
  }
  verts[1].color = m_col;

  verts[2].x = x[2]; verts[2].y = y[2]; verts[2].z = z[2];
  verts[2].tu = texture.x2;   verts[2].tv = texture.y2;
  verts[2].tu2 = diffuse.x2;  verts[2].tv2 = diffuse.y2;
  verts[2].color = m_col;

  verts[3].x = x[3]; verts[3].y = y[3]; verts[3].z = z[3];
  if (orientation & 4)
  {
    verts[3].tu = texture.x2;
    verts[3].tv = texture.y1;
  }
  else
  {
    verts[3].tu = texture.x1;
    verts[3].tv = texture.y2;
  }
  if (m_info.orientation & 4)
  {
    verts[3].tu2 = diffuse.x2;
    verts[3].tv2 = diffuse.y1;
  }
  else
  {
    verts[3].tu2 = diffuse.x1;
    verts[3].tv2 = diffuse.y2;
  }
  verts[3].color = m_col;

#ifdef TARGET_X360
  std::swap(verts[0], verts[1]);
  CServiceBroker::GetWinSystem()->GetGfxContext().Get3DDevice()->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, verts, sizeof(CUSTOMVERTEX));
#else
  CServiceBroker::GetWinSystem()->GetGfxContext().Get3DDevice()->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, verts, sizeof(CUSTOMVERTEX));
#endif
}

void CGUITextureD3D::DrawQuad(const CRect& rect,
                              UTILS::COLOR::Color color,
                              CTexture* texture,
                              const CRect* texCoords)
{
  struct CUSTOMVERTEX {
      FLOAT x, y, z;
      DWORD color;
      FLOAT tu, tv;   // Texture coordinates
      FLOAT tu2, tv2;
  };

  LPDIRECT3DDEVICE8 p3DDevice = CServiceBroker::GetWinSystem()->GetGfxContext().Get3DDevice();

#ifdef TARGET_X360
  p3DDevice->SetTexture(0, texture ? texture->GetTextureObject() : NULL);
  BindShader(texture ? TEXTURED : SOLID);
#else
  if (texture)
  {
    // Set state to render the image
    p3DDevice->SetTexture( 0, texture->GetTextureObject() );
    p3DDevice->SetTextureStageState( 0, D3DTSS_COLOROP, D3DTOP_MODULATE );
    p3DDevice->SetTextureStageState( 0, D3DTSS_COLORARG1, D3DTA_TEXTURE );
    p3DDevice->SetTextureStageState( 0, D3DTSS_COLORARG2, D3DTA_DIFFUSE );
    p3DDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP, D3DTOP_MODULATE );
    p3DDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE );
    p3DDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE );
    p3DDevice->SetTextureStageState( 1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    p3DDevice->SetTextureStageState( 1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
  }
  else
    p3DDevice->SetTexture( 0, NULL );

  p3DDevice->SetRenderState( D3DRS_ALPHATESTENABLE, TRUE );
  p3DDevice->SetRenderState( D3DRS_ALPHAREF, 0 );
  p3DDevice->SetRenderState( D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL );
  p3DDevice->SetRenderState( D3DRS_ZENABLE, FALSE );
  p3DDevice->SetRenderState( D3DRS_FOGENABLE, FALSE );
  p3DDevice->SetRenderState( D3DRS_FOGTABLEMODE, D3DFOG_NONE );
  p3DDevice->SetRenderState( D3DRS_FILLMODE, D3DFILL_SOLID );
  p3DDevice->SetRenderState( D3DRS_CULLMODE, D3DCULL_NONE );
  p3DDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, TRUE );
  p3DDevice->SetRenderState( D3DRS_SRCBLEND, D3DBLEND_SRCALPHA );
  p3DDevice->SetRenderState( D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA );
  p3DDevice->SetRenderState( D3DRS_LIGHTING, FALSE);

#ifdef HAS_XBOX_D3D
  p3DDevice->SetRenderState( D3DRS_YUVENABLE, FALSE);
#endif
  p3DDevice->SetVertexShader( D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX2 );
#endif

  CRect coords = texCoords ? *texCoords : CRect(0.0f, 0.0f, 1.0f, 1.0f);
  CUSTOMVERTEX verts[4] = {
    { rect.x1 - 0.5f, rect.y1 - 0.5f, 0, color, coords.x1, coords.y1, 0, 0 },
    { rect.x2 - 0.5f, rect.y1 - 0.5f, 0, color, coords.x2, coords.y1, 0, 0 },
    { rect.x2 - 0.5f, rect.y2 - 0.5f, 0, color, coords.x2, coords.y2, 0, 0 },
    { rect.x1 - 0.5f, rect.y2 - 0.5f, 0, color, coords.x1, coords.y2, 0, 0 },
  };
#ifdef TARGET_X360
  std::swap(verts[0], verts[1]);
  p3DDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, verts, sizeof(CUSTOMVERTEX));
#else
  p3DDevice->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, verts, sizeof(CUSTOMVERTEX));
#endif

  if (texture)
    p3DDevice->SetTexture( 0, NULL );
}
