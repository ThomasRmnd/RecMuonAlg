#include "loader/BasicLoader.hpp"

#include "SniperKernel/SniperLog.h"
#include "SniperKernel/ToolFactory.h"

DECLARE_TOOL(BasicLoader);

bool BasicLoader::load(JM::NavBuffer* buf) {
    if (!buf) {
        LogError << "NavBuffer is nullptr\n";
        return false;
    }
    JM::EvtNavigator* nav = buf->curEvt();

    unload();
    if (!loadNav(nav)) return false;

    return true;
}