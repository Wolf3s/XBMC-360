#include "RenderManager.h"
#include "XBoxRenderer.h"
#include "guilib/LocalizeStrings.h"
#include "messaging/ApplicationMessenger.h"
#include "utils\Log.h"
#include "guilib\GraphicContext.h"
#include "settings/Settings.h"
#include "settings/SettingsComponent.h"

CRenderManager g_renderManager;

#define MAXPRESENTDELAY 500

CRenderManager::CRenderManager()
{
	m_pRenderer = NULL;
	m_bPauseDrawing = false;
	m_bIsStarted = false;
	m_dwPresentTime = 0;
	m_rendermethod = RENDER_HQ_RGB_SHADER;
}

CRenderManager::~CRenderManager()
{
	m_pRenderer = NULL;
	m_bIsStarted = false;	  
}

void CRenderManager::Update(bool bPauseDrawing)
{
	auto locks = g_graphicsContext.ExitDevice();
	CExclusiveLock lock(m_sharedSection);
	g_graphicsContext.RestoreDevice(locks);

	m_bPauseDrawing = bPauseDrawing;
	if (m_pRenderer)
	{
		m_pRenderer->Update(bPauseDrawing);
	}
}

void CRenderManager::RenderUpdate(bool clear, DWORD flags, DWORD alpha)
{
	auto locks = g_graphicsContext.ExitDevice();
	CSharedLock lock(m_sharedSection);
	g_graphicsContext.RestoreDevice(locks);

	if (m_pRenderer)
		m_pRenderer->RenderUpdate(clear, flags, alpha);
}

bool CRenderManager::PreInit()
{
	auto locks = g_graphicsContext.ExitDevice();
	CExclusiveLock lock(m_sharedSection);
	g_graphicsContext.RestoreDevice(locks);

	m_bIsStarted = false;
	m_bPauseDrawing = false;

	if (!m_pRenderer)
	{ 
		// No renderer
		m_rendermethod = CServiceBroker::GetSettingsComponent()->GetSettings()->GetInt("videoplayer.rendermethod");
		
		if (m_rendermethod == RENDER_LQ_RGB_SHADER)
		{
			CLog::Log(LOGDEBUG, __FUNCTION__" - Selected LQShader-Renderer");
			m_pRenderer = (CBaseRenderer*) new CPixelShaderRenderer(g_graphicsContext.Get3DDevice());
		}
		else // if (m_rendermethod == RENDER_HQ_RGB_SHADER)
		{
			CLog::Log(LOGDEBUG, __FUNCTION__" - Selected HQShader-Renderer (Xenos)");
			m_pRenderer = (CBaseRenderer*) new CPixelShaderRendererXenos(g_graphicsContext.Get3DDevice());
		}
	}

	if (!m_pRenderer)
	{
		CLog::Log(LOGERROR, "%s - no renderer could be created", __FUNCTION__);
		return false;
	}

	return m_pRenderer->PreInit();
}

bool CRenderManager::Configure(int width, int height, int d_width, int d_height, unsigned flags)
{
	auto locks = g_graphicsContext.ExitDevice();
	CExclusiveLock lock(m_sharedSection);      

	if(!m_pRenderer) 
	{
		g_graphicsContext.RestoreDevice(locks);
		CLog::Log(LOGERROR, "%s called without a valid Renderer object", __FUNCTION__);
		return false;
	}

	bool result = m_pRenderer->Configure(width, height, d_width, d_height);
	if(result)
	{
		if(flags & CONF_FLAGS_FULLSCREEN)
		{
//			lock.Leave();
			CServiceBroker::GetAppMessenger()->PostMsg(TMSG_SWITCHTOFULLSCREEN);
//			lock.Enter();
		}
//		m_pRenderer->Update(false);
		m_bIsStarted = true;
	}
  
	g_graphicsContext.RestoreDevice(locks);

	return result;
}

bool CRenderManager::IsConfigured()
{
	if(!m_pRenderer)
		return false;

	return m_pRenderer->IsConfigured();
}

bool CRenderManager::GetImage(YV12Image* image)
{
	if(!m_pRenderer) 
	{
		CLog::Log(LOGERROR, "%s called without a valid Renderer object", __FUNCTION__);
		return false;
	}
	return m_pRenderer->GetImage(image);
}

void CRenderManager::ReleaseImage()
{
	if(!m_pRenderer) 
	{
		CLog::Log(LOGERROR, "%s called without a valid Renderer object", __FUNCTION__);
		return;
	}
	m_pRenderer->ReleaseImage();
}

void CRenderManager::PrepareDisplay()
{
    CSharedLock lock(m_sharedSection);

//	if (m_bPauseDrawing) return;

    if (m_pRenderer)
		m_pRenderer->PrepareDisplay();
}

void CRenderManager::FlipPage(DWORD delay /* = 0LL*/, int source /*= -1*/, EFIELDSYNC sync /*= FS_NONE*/)
{
	DWORD timestamp = 0;

	if(delay > MAXPRESENTDELAY) delay = MAXPRESENTDELAY;

	if(delay > 0)
		timestamp = GetTickCount() + delay;


	if(!m_pRenderer) 
	{
		CLog::Log(LOGERROR, "%s called without a valid Renderer object", __FUNCTION__);
		return;
	}

	while(timestamp > GetTickCount()/* && !CThread::m_bStop*/)
		Sleep(1);

	m_pRenderer->FlipPage();
}

void CRenderManager::UnInit()
{
	m_bIsStarted = false;

	if (m_pRenderer)
	{
		m_pRenderer->UnInit();
		delete m_pRenderer; 
		m_pRenderer = NULL; 
	}
}

void CRenderManager::SetViewMode(int iViewMode)
{
	CSharedLock lock(m_sharedSection);
	if (m_pRenderer)
		m_pRenderer->SetViewMode(iViewMode);
}

void CRenderManager::GetVideoRect(RECT& source, RECT& destination)
{
	CSharedLock lock(m_sharedSection);
	if (m_pRenderer)
		m_pRenderer->GetVideoRect(source, destination);
}

float CRenderManager::GetAspectRatio()
{
	CSharedLock lock(m_sharedSection);
	return m_pRenderer ? m_pRenderer->GetAspectRatio() : 1.0f;
}

RESOLUTION CRenderManager::GetResolution()
{
	return g_graphicsContext.GetVideoResolution();
}

void CXBoxRenderer::SettingOptionsRenderMethodsFiller(const boost::shared_ptr<const CSetting>& setting,
                                                     IntegerSettingOptions& list, int& current, void* data)
{
	list.push_back(IntegerSettingOption(g_localizeStrings.Get(13355), RENDER_LQ_RGB_SHADER));
	list.push_back(IntegerSettingOption(g_localizeStrings.Get(13357), RENDER_HQ_RGB_SHADER));
}
