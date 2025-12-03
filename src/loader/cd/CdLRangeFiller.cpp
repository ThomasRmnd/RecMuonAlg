#include "loader/cd/CdLRangeFiller.hpp"

#include "SniperKernel/SniperLog.h"
#include "SniperKernel/ToolFactory.h"

#include "Event/CdLpmtCalibHeader.h"
#include "EvtNavigator/EvtNavHelper.h"

#include "utils/LoadHelper.hpp"

DECLARE_TOOL(CdLRangeFiller);

CdLRangeFiller::CdLRangeFiller(const std::string& name) :
    RangeFiller<CdFillerTag>{name}
{
    declProp("PmtTimeReso", m_res_20inch = 8.0);
}

bool CdLRangeFiller::configure() {
    m_pmt_svc = getSvc<IPMTParamSvc>("PMTParamSvc");
    if (!m_pmt_svc) return false;
    return true;
}

std::size_t CdLRangeFiller::size() {
    return (m_pmt_svc ? m_pmt_svc->get_NTotal_CD_LPMT() : 0ul);
}

bool CdLRangeFiller::loadGeom() {
    if (!m_pmt_svc) {
        LogError << "PMTParamSvc is nullptr\n";
        return false;
    }
    return details::loadCdGeom(m_first, m_last, m_pmt_svc, m_res_20inch, 0.0);
}

FillingResult CdLRangeFiller::fill(JM::EvtNavigator* nav) {
    std::size_t count = 0ul;
    JM::CdLpmtCalibHeader* cdl_hdr = JM::getHeaderObject<JM::CdLpmtCalibHeader>(nav);
    if (cdl_hdr && cdl_hdr->event()) {
        const std::list<JM::CalibPmtChannel*>& clb_list = cdl_hdr->event()->calibPMTCol();
        count += clb_list.size();
        LogInfo << "Loading " << clb_list.size() << " 20-inch PMTs for CD\n";
        if (!loadCol(clb_list)) return {false, 0ul};
    }
    return {true, count};
}

bool CdLRangeFiller::loadCol(const std::list<JM::CalibPmtChannel*>& clb_list) {
    return details::loadCol(clb_list.begin(), clb_list.end(), m_first, m_last);
}