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
    m_pmt_svc = getSvc<IPMTParamSvc>("PMTParamSvc");
    if (!m_pmt_svc) return false;
    return true;
}

std::size_t CdSRangeFiller::size() {
    return (m_pmt_svc ? m_pmt_svc->get_NTotal_CD_SPMT() : 0ul);
}

bool CdSRangeFiller::loadGeom() {
    if (!m_pmt_svc) {
        LogError << "PMTParamSvc is nullptr\n";
        return false;
    }
    m_nb_lpmts = m_pmt_svc->get_NTotal_CD_LPMT();
    for (PmtTable::iterator it = m_first; it != m_last; ++it) {
        int idx = CdID::offset_cd_spmt(m_nb_lpmts + std::distance(m_first, it));
        Identifier id = Identifier(CdID::id(idx, 0));
        if (!CdID::is3inch(id)) {
            LogError << "PMT (id: " << id << ") is not a 3-inch PMT\n";
            return false;
        }
        it->pmtid = id.getValue();
        it->value = id.getValue();
        it->used = false;
        TVector3 pos(m_pmt_svc->getPMTX(idx), m_pmt_svc->getPMTY(idx), m_pmt_svc->getPMTZ(idx));
        if (pos == TVector3(0.0, 0.0, 0.0)) {
            LogError << "Cannot retrieve the position of the PMT " << id << '\n';
            return false;
        }
        it->pos = pos;
        it->loc = 1;
        it->res = m_res_3inch;
        it->type = Pmttype::_PMTINCH3;
    }
    return true;
}

FillingResult CdSRangeFiller::fill(JM::EvtNavigator* nav) {
    std::size_t count = 0ul;
    JM::CdSpmtCalibHeader* cds_hdr = JM::getHeaderObject<JM::CdSpmtCalibHeader>(nav);
    if (cds_hdr && cds_hdr->event()) {
        const std::list<JM::CalibPmtChannel*>& clb_list = cds_hdr->event()->calibPMTCol();
        count += clb_list.size();
        LogInfo << "Loading " << clb_list.size() << " 3-inch PMTs for CD\n";
        if (!loadCol(clb_list)) return {false, 0ul};
    }
    return {true, count};
}

bool CdSRangeFiller::loadCol(const std::list<JM::CalibPmtChannel*>& clb_list) {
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