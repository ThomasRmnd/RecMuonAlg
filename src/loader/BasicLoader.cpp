#include "loader/BasicLoader.hpp"

#include "SniperKernel/SniperLog.h"
#include "SniperKernel/ToolFactory.h"

DECLARE_TOOL(BasicLoader);

bool BasicLoader::load(JM::NavBuffer* buf) {
    if (!buf) {
        LogError << "NavBuffer is nullptr\n";
        return false;
    }
    unload();
    if (!loadNav(buf->curEvt())) return false;

    return true;
}