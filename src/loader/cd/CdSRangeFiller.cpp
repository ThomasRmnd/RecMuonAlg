#include "loader/cd/CdSRangeFiller.hpp"

#include "SniperKernel/SniperLog.h"
#include "SniperKernel/ToolFactory.h"

#include "Event/CdSpmtCalibHeader.h"
#include "EvtNavigator/EvtNavHelper.h"
#include "Identifier/CdID.h"

DECLARE_TOOL(CdSRangeFiller);

CdSRangeFiller::CdSRangeFiller(const std::string& name) :
    RangeFiller<CdFillerTag>{name}
{
    declProp("PmtTimeReso", m_res_3inch = 1.0);
}

bool CdSRangeFiller::configure() {
    m_rg_svc = getSvc<IRecGeomSvc>("RecGeomSvc");
    if (!m_rg_svc) return false;
    return true;
}

std::size_t CdSRangeFiller::size() {
    if (!m_rg_svc || !m_rg_svc->getCdGeom()) return 0ul;
    return m_rg_svc->getCdGeom()->findPmt3inchNum();
}

bool CdSRangeFiller::loadGeom() {
    if (!m_rg_svc) {
        LogError << "RecGeomSvc is nullptr\n";
        return false;
    }
    CdGeom* geom = m_rg_svc->getCdGeom();
    if (!geom) {
        LogError << "CdGeom is nullptr\n";
        return false;
    }
    m_nb_lpmts = geom->findPmt20inchNum();
    for (PmtTable::iterator it = m_first; it != m_last; ++it) {
        Identifier id = Identifier(CdID::id(CdID::offset_cd_spmt(m_nb_lpmts + std::distance(m_first, it)), 0));
        if (!CdID::is3inch(id)) {
            LogError << "PMT (id: " << id << ") is not a 3-inch PMT\n";
            return false;
        }
        PmtGeom* pmt = geom->getPmt(id);
        if (!pmt) {
            LogError << "Failed to get PMT (id: " << id << ") for CD\n";
            return false;
        }
        it->pmtid = id.getValue();
        it->value = id.getValue();
        it->used = false;
        it->pos = pmt->getCenter();
        it->loc = 1;
        it->res = m_res_3inch;
        it->type = Pmttype::_PMTINCH3;
    }
    return true;
}

bool CdSRangeFiller::fill(JM::EvtNavigator* nav) {
    JM::CdSpmtCalibHeader* cds_hdr = JM::getHeaderObject<JM::CdSpmtCalibHeader>(nav);
    if (cds_hdr && cds_hdr->event()) {
        const std::list<JM::CalibPmtChannel*>& clb_list = cds_hdr->event()->calibPMTCol();
        LogInfo << "Loading " << clb_list.size() << " 3-inch PMTs for CD\n";
        if (!loadCol(clb_list)) return false;
    }
    return true;
}

bool CdSRangeFiller::loadCol(const std::list<JM::CalibPmtChannel*>& clb_list) {
    if (!m_rg_svc) {
        LogError << "RecGeomSvc is nullptr\n";
        return false;
    }
    CdGeom* geom = m_rg_svc->getCdGeom();
    if (!geom) {
        LogError << "CdGeom is nullptr\n";
        return false;
    }
    for (std::list<JM::CalibPmtChannel*>::const_iterator it = clb_list.begin(); it != clb_list.end(); ++it) {
        Identifier id = Identifier((*it)->pmtId());
        int i = CdID::module(id) - m_nb_lpmts;

        if (i < 0 || std::distance(m_first, m_last) <= i) {
            LogError << "PMT (id: " << id << ") is out of range. Index is " << i << ", while the range is " << std::distance(m_first, m_last) << '\n';
            return false;
        }

        PmtTable::iterator it_table = m_first + static_cast<std::ptrdiff_t>(i);
        it_table->used = true;
        it_table->q = (*it)->nPE();
        it_table->fht = (*it)->firstHitTime();
        it_table->hitq = (*it)->charge();
        it_table->hittime = (*it)->time();
    }
    return true;
}