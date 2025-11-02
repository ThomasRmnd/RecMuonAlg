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
    m_rg_svc = getSvc<IRecGeomSvc>("RecGeomSvc");
    if (!m_rg_svc) return false;
    return true;
}

std::size_t WpRangeFiller::size() {
    if (!m_rg_svc || !m_rg_svc->getWpGeom()) return 0ul;
    return m_rg_svc->getWpGeom()->getPmtNum();
}

bool WpRangeFiller::loadGeom() {
    if (!m_rg_svc) {
        LogError << "RecGeomSvc is nullptr\n";
        return false;
    }
    WpGeom* geom = m_rg_svc->getWpGeom();
    if (!geom) {
        LogError << "CdGeom is nullptr\n";
        return false;
    }
    for (PmtTable::iterator it = m_first; it != m_last; ++it) {
        Identifier id = Identifier(WpID::id(WpID::offset_WP_VPMT(std::distance(m_first, it)), 0));
        PmtGeom* pmt = geom->getPmt(id);
        if (!pmt) {
            LogError << "Failed to get PMT for WP of ID: " << id << '\n';
            return false;
        }
        it->pmtid = id.getValue();
        it->value = static_cast<int>(id.getValue());
        it->used = false;
        it->pos = pmt->getCenter();
        it->loc = 2;
        it->res = m_res_wp;
        it->type = Pmttype::_PMTINCH20;
    }
    return true;
}

bool WpRangeFiller::fill(JM::EvtNavigator* nav) {
    JM::WpCalibHeader* wp_hdr = JM::getHeaderObject<JM::WpCalibHeader>(nav);
    if (wp_hdr && wp_hdr->event()) {
        const std::list<JM::CalibPmtChannel*>& clb_list = wp_hdr->event()->calibPMTCol();
        LogInfo << "Loading " << clb_list.size() << " WP PMTs\n";
        if (!loadCol(clb_list)) return false;
    }
    return true;
}

bool WpRangeFiller::loadCol(const std::list<JM::CalibPmtChannel*>& clb_list) {
    return details::loadCol(clb_list.begin(), clb_list.end(), m_first, m_last);
}