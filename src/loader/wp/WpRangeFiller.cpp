#include "loader/wp/WpRangeFiller.hpp"

#include "SniperKernel/SniperLog.h"
#include "SniperKernel/ToolFactory.h"

#include "Event/WpCalibHeader.h"
#include "EvtNavigator/EvtNavHelper.h"
#include "Identifier/WpID.h"

#include "utils/LoadHelper.hpp"

DECLARE_TOOL(WpRangeFiller);

WpRangeFiller::WpRangeFiller(const std::string& name) : 
    RangeFiller<WpFillerTag>{name}
{
    declProp("PmtTimeReso", m_res_wp = 8.0);
}

bool WpRangeFiller::configure() {
    m_pmt_svc = getSvc<IPMTParamSvc>("PMTParamSvc");
    if (!m_pmt_svc) return false;
    return true;
}

std::size_t WpRangeFiller::size() {
    return (m_pmt_svc ? m_pmt_svc->get_NTotal_WP_LPMT() : 0ul);
}

bool WpRangeFiller::loadGeom() {
    if (!m_pmt_svc) {
        LogError << "PMTParamSvc is nullptr\n";
        return false;
    }
    for (PmtTable::iterator it = m_first; it != m_last; ++it) {
        int idx = WpID::offset_WP_VPMT(std::distance(m_first, it));
        Identifier id = Identifier(WpID::id(idx, 0));
        it->pmtid = id.getValue();
        it->value = static_cast<int>(id.getValue());
        it->used = false;
        TVector3 pos(m_pmt_svc->getPMTX(idx), m_pmt_svc->getPMTY(idx), m_pmt_svc->getPMTZ(idx));
        if (pos == TVector3(0.0, 0.0, 0.0)) {
            LogError << "Cannot retrieve the position of the PMT " << id << '\n';
            return false;
        }
        it->pos = pos;
        it->loc = 2;
        it->res = m_res_wp;
        it->type = Pmttype::_PMTINCH20;
    }
    return true;
}

FillingResult WpRangeFiller::fill(JM::EvtNavigator* nav) {
    std::size_t count = 0ul;
    JM::WpCalibHeader* wp_hdr = JM::getHeaderObject<JM::WpCalibHeader>(nav);
    if (wp_hdr && wp_hdr->event()) {
        const std::list<JM::CalibPmtChannel*>& clb_list = wp_hdr->event()->calibPMTCol();
        count += clb_list.size();
        LogInfo << "Loading " << clb_list.size() << " WP PMTs\n";
        if (!loadCol(clb_list)) return {false, 0ul};
    }
    return {true, count};
}

bool WpRangeFiller::loadCol(const std::list<JM::CalibPmtChannel*>& clb_list) {
    return details::loadCol(clb_list.begin(), clb_list.end(), m_first, m_last);
}