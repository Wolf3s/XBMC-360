#pragma once

#include "windowing/GraphicContext.h"

#ifdef TARGET_X360
#define g_graphicsContext (CServiceBroker::GetWinSystem()->GetGfxContext())
#endif
