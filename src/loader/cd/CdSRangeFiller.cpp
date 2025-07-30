#include "loader/cd/CdSRangeFiller.hpp"

#include "SniperKernel/ToolFactory.h"

#include "Event/CdSpmtCalibHeader.h"
#include "EvtNavigator/EvtNavHelper.h"
#include "Identifier/CdID.h"

#include "utils/LoadHelper.hpp"

CdSRangeFiller::CdSRangeFiller(const std::string& name, double res_3inch) :
    RangeFiller<CdGeom>{name},
    m_res_3inch{res_3inch}
{}

std::size_t CdSRangeFiller::size() {
    if (!initGeomSvc()) {
        throw std::runtime_error("You need first to set the geometry");
    }
    return m_geom->findPmt3inchNum();
}

bool CdSRangeFiller::loadGeom() {
    return details::loadCdGeom(m_first, m_last, m_geom, 0.0, m_res_3inch);
}

bool CdSRangeFiller::fill(JM::EvtNavigator* nav) {
    JM::CdSpmtCalibHeader* cds_hdr = JM::getHeaderObject<JM::CdSpmtCalibHeader>(nav);
    if (cds_hdr) {
        if (cds_hdr->event()) {
            const std::list<JM::CalibPmtChannel*>& clb_list = cds_hdr->event()->calibPMTCol();
            LogInfo << "Loading " << clb_list.size() << " 3-inch PMTs for CD\n";
            if (!loadCol(clb_list)) return false;
        }
    }
    return true;
}

bool CdSRangeFiller::loadCol(const std::list<JM::CalibPmtChannel*>& clb_list) {
    return details::loadCol(clb_list.begin(), clb_list.end(), m_first, m_last);
}