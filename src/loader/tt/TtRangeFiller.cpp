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
}

bool TtRangeFiller::configure() {
    m_rg_svc = getSvc<IRecGeomSvc>("RecGeomSvc");
    if (!m_rg_svc) return false;

    m_ttg_svc = getSvc<ITTGeomSvc>("TTGeomSvc");
    if (!m_ttg_svc) return false;

    return true;
}

std::size_t TtRangeFiller::size() {
    if (!m_rg_svc || !m_rg_svc->getTtGeom()) return 0ul;
    return m_rg_svc->getTtGeom()->getChannelNum();
}

bool TtRangeFiller::loadGeom() {
    if (!m_rg_svc) {
        LogError << "RecGeomSvc is nullptr\n";
        return false;
    }
    TtGeom* geom = m_rg_svc->getTtGeom();
    if (!geom) {
        LogError << "CdGeom is nullptr\n";
        return false;
    }
    std::map<double, std::size_t> height2count;
    std::map<Identifier, PmtGeom*>::const_iterator itgeom = geom->cbegin();
    for (PmtTable::iterator it = m_first; it != m_last; ++it) {
        if (itgeom == geom->cend()) {
            LogError << "Failed to get PmtGeom instance of index: " << std::distance(m_first, it) << '\n';
            return false;
        }
        it->pmtid = itgeom->first;
        it->value = static_cast<int>(itgeom->first);
        it->used = false;
        it->pos = itgeom->second->getCenter();
        it->loc = 3;
        it->res = m_res_tt;
        it->type = Pmttype::_PMTTT;
        ++(height2count[geom->getChannel(itgeom->first)->getCenter().Z() - m_ttg_svc->getChannelPos(itgeom->first, 2)]);
        ++itgeom;
    }
    for (auto& [key, val] : height2count) {
        std::cout << key << ": " << val << '\n';
    }
    std::cin.get();
    return true;
}

bool TtRangeFiller::fill(JM::EvtNavigator* nav) {
    JM::TtCalibHeader* tt_hdr = JM::getHeaderObject<JM::TtCalibHeader>(nav);
    if (tt_hdr && tt_hdr->event()) {
        const std::list<JM::CalibTtChannel*>& clb_list = tt_hdr->event()->calibTtCol();
        LogInfo << "Loading " << clb_list.size() << " TT PMTs\n";
        if (!loadCol(clb_list)) return false;
    }
    return true;
}

bool TtRangeFiller::loadCol(const std::list<JM::CalibTtChannel*>& clb_list) {
    PmtTable::iterator it = m_first;
    for (const JM::CalibTtChannel* pmt : clb_list) {
        Identifier id = TtID::id(pmt->pmtId());
        if (std::distance(m_first, m_last) <= std::distance(m_first, it)) {
            LogError << "Mismatch between data and geometry, ID: " << id << ", index: " << std::distance(m_first, it) << '\n';
        }
        it->pmtid = pmt->pmtId();
        it->value = static_cast<int>(pmt->pmtId());
        it->used = true;
        it->q = pmt->nPE();
        it->fht = pmt->time();
        it->pos = TVector3(
            m_ttg_svc->getChannelPos(id, 0), 
            m_ttg_svc->getChannelPos(id, 1), 
            m_ttg_svc->getChannelPos(id, 2)
        );
        ++it;
    }
    return true;
}