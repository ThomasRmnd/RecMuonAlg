#ifndef RECMUONALG_LOADER_CD_CDLRANGEFILLER_HPP_
#define RECMUONALG_LOADER_CD_CDLRANGEFILLER_HPP_

#include <list>

#include "Event/CalibPmtChannel.h"
#include "Geometry/IPMTParamSvc.h"
#include "Geometry/IRecGeomSvc.hh"

#include "loader/RangeFiller.hpp"

class CdLRangeFiller : public RangeFiller<CdFillerTag> {

public:

    CdLRangeFiller(const std::string& name);

    ~CdLRangeFiller() override = default;

    bool configure() override;

    std::size_t size() override;

    bool fill(JM::EvtNavigator* nav) override;

protected:

    double m_res_20inch;

    IRecGeomSvc* m_rg_svc;
    IPMTParamSvc* m_pmt_svc;

    bool loadGeom() override;
    bool loadCol(const std::list<JM::CalibPmtChannel*>& clb_list);

};

#endif // RECMUONALG_LOADER_CD_CDLRANGEFILLER_HPP_