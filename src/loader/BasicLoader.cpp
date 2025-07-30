#include "loader/BasicLoader.hpp"

#include "SniperKernel/SniperLog.h"

bool BasicLoader::load(JM::NavBuffer* buf) {
    if (!buf) {
        LogError << "NavBuffer is nullptr\n";
        return false;
    }
    JM::EvtNavigator* nav = buf->curEvt();
    if (!nav) {
        LogError << "EvtNavigator is nullptr\n";
        return false;
    }

    unload();
    
    if (m_cd_filler && !m_cd_filler->fill(nav)) return false;
    if (m_wp_filler && !m_wp_filler->fill(nav)) return false;
    if (m_tt_filler && !m_tt_filler->fill(nav)) return false;

    return true;
}