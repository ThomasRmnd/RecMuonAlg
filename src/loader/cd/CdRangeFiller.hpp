#ifndef RECMUONALG_LOADER_CD_CDRANGEFILLER_HPP_
#define RECMUONALG_LOADER_CD_CDRANGEFILLER_HPP_

#include <list>

#include "Event/CalibPmtChannel.h"
#include "Geometry/IPMTParamSvc.h"
#include "Geometry/IRecGeomSvc.hh"

#include "loader/RangeFiller.hpp"

class CdRangeFiller : public RangeFiller<CdFillerTag> {

public:

    CdRangeFiller(const std::string& name);

    ~CdRangeFiller() override = default;

    bool configure() override;

    std::size_t size() override;

    bool fill(JM::EvtNavigator* nav) override;

protected:

    double m_res_20inch;
    double m_res_3inch;

    IRecGeomSvc* m_rg_svc;
    IPMTParamSvc* m_pmt_svc;

    bool loadGeom() override;
    bool loadCol(const std::list<JM::CalibPmtChannel*>& clb_list);

};

#endif // RECMUONALG_LOADER_CD_CDRANGEFILLER_HPP_