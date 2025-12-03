#include "loader/tt/TtRangeFiller.hpp"

#include "SniperKernel/SniperLog.h"
#include "SniperKernel/ToolFactory.h"

#include "Event/TtCalibHeader.h"
#include "EvtNavigator/EvtNavHelper.h"
#include "Identifier/TtID.h"
#include "Identifier/JunoDetectorID.h"

DECLARE_TOOL(TtRangeFiller);

TtRangeFiller::TtRangeFiller(const std::string& name) :
    RangeFiller<TtFillerTag>{name} 
{
    declProp("PmtTimeReso", m_res_tt = 2.0); // TODO: placeholder value, find the true one
    declProp("TTGeomFilename", m_filename = "data/Detector/Geometry/TopTracker/ChannelPosition.txt");
}

bool TtRangeFiller::configure() {
    m_ttg_hlpr = std::make_unique<TTGeomHelper>(m_filename);
    if (!m_ttg_hlpr || !m_ttg_hlpr->fill()) return false;
    return true;
}

std::size_t TtRangeFiller::size() {
    return (m_ttg_hlpr ? m_ttg_hlpr->size() : 0ul);
}

bool TtRangeFiller::loadGeom() {
    if (!m_ttg_hlpr) {
        LogError << "TTGeomHelper is nullptr\n";
        return false;
    }
    TTGeomHelper::vector_type::const_iterator itgeom = m_ttg_hlpr->begin();
    for (PmtTable::iterator it = m_first; it != m_last; ++it) {
        if (itgeom == m_ttg_hlpr->cend()) {
            LogError << "Failed to get PmtGeom instance of index: " << std::distance(m_first, it) << '\n';
            return false;
        }
        it->pmtid = itgeom->first;
        it->value = static_cast<int>(itgeom->first);
        it->used = false;
        it->pos = itgeom->second;
        it->loc = 3;
        it->res = m_res_tt;
        it->type = Pmttype::_PMTTT;
        ++itgeom;
    }
    m_ttg_hlpr->clear_position();
    return true;
}

FillingResult TtRangeFiller::fill(JM::EvtNavigator* nav) {
    std::size_t count = 0ul;
    JM::TtCalibHeader* tt_hdr = JM::getHeaderObject<JM::TtCalibHeader>(nav);
    if (tt_hdr && tt_hdr->event()) {
        const std::list<JM::CalibTtChannel*>& clb_list = tt_hdr->event()->calibTtCol();
        count += clb_list.size();
        LogInfo << "Loading " << clb_list.size() << " TT PMTs\n";
        if (!loadCol(clb_list)) return {false, 0ul};
    }
    return {true, count};
}

bool TtRangeFiller::loadCol(const std::list<JM::CalibTtChannel*>& clb_list) {
    if (!m_ttg_hlpr) {
        LogError << "TTGeomHelper is nullptr\n";
        return false;
    }
    for (const JM::CalibTtChannel* pmt : clb_list) {
        Identifier id = TtID::id(pmt->pmtId());
        std::ptrdiff_t i = m_ttg_hlpr->index(id);
        if (i < 0 || std::distance(m_first, m_last) <= i) {
            LogError << "Mismatch between data and geometry, ID: " << id << ", index: " << i << '\n';
        }
        PmtTable::iterator it_table = m_first + i;
        it_table->used = true;
        it_table->q = pmt->nPE();
        it_table->fht = pmt->time();
    }
    return true;
}