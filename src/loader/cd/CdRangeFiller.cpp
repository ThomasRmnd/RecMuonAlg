#include "loader/cd/CdRangeFiller.hpp"

#include "SniperKernel/SniperLog.h"
#include "SniperKernel/ToolFactory.h"

#include "Event/CdLpmtCalibHeader.h"
#include "Event/CdSpmtCalibHeader.h"
#include "EvtNavigator/EvtNavHelper.h"

#include "utils/LoadHelper.hpp"

DECLARE_TOOL(CdRangeFiller);

CdRangeFiller::CdRangeFiller(const std::string& name) :
    RangeFiller<CdFillerTag>{name}
{
    declProp("Pmt3inchTimeReso", m_res_3inch = 1.0);
    declProp("Pmt20inchTimeReso", m_res_20inch = 8.0);
}

bool CdRangeFiller::configure() {
    m_pmt_svc = getSvc<IPMTParamSvc>("PMTParamSvc");
    if (!m_pmt_svc) return false;
    return true;
}

std::size_t CdRangeFiller::size() {
    return (m_pmt_svc ? m_pmt_svc->get_NTotal_CD_LPMT() + m_pmt_svc->get_NTotal_CD_SPMT() : 0ul);
}

bool CdRangeFiller::loadGeom() {
    if (!m_pmt_svc) {
        LogError << "PMTParamSvc is nullptr\n";
        return false;
    }
    return details::loadCdGeom(m_first, m_last, m_pmt_svc, m_res_20inch, m_res_3inch);
}

FillingResult CdRangeFiller::fill(JM::EvtNavigator* nav) {
    std::size_t count = 0ul;
    JM::CdLpmtCalibHeader* cdl_hdr = JM::getHeaderObject<JM::CdLpmtCalibHeader>(nav);
    if (cdl_hdr && cdl_hdr->event()) {
        const std::list<JM::CalibPmtChannel*>& clb_list = cdl_hdr->event()->calibPMTCol();
        count += clb_list.size();
        LogInfo << "Loading " << clb_list.size() << " 20-inch PMTs for CD\n";
        if (!loadCol(clb_list)) return {false, 0ul};
    }
    JM::CdSpmtCalibHeader* cds_hdr = JM::getHeaderObject<JM::CdSpmtCalibHeader>(nav);
    if (cds_hdr && cds_hdr->event()) {
        const std::list<JM::CalibPmtChannel*>& clb_list = cds_hdr->event()->calibPMTCol();
        count += clb_list.size();
        LogInfo << "Loading " << clb_list.size() << " 3-inch PMTs for CD\n";
        if (!loadCol(clb_list)) return {false, 0ul};
    }
    return {true, count};
}

bool CdRangeFiller::loadCol(const std::list<JM::CalibPmtChannel*>& clb_list) {
    return details::loadCol(clb_list.begin(), clb_list.end(), m_first, m_last);
}