#include "loader/BasicLoader.hpp"

#include "SniperKernel/SniperLog.h"
#include "SniperKernel/ToolFactory.h"

DECLARE_TOOL(BasicLoader);

LoadingResult BasicLoader::load(JM::NavBuffer* buf) {
    if (!buf) {
        LogError << "NavBuffer is nullptr\n";
        return {false, 0ul, 0ul, 0ul};
    }
    unload();
    return loadNav(buf->curEvt());
}