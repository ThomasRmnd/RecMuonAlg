#ifndef RECMUONALG_LOADER_CD_CDSRANGEFILLER_HPP_
#define RECMUONALG_LOADER_CD_CDSRANGEFILLER_HPP_

#include <list>

#include "Event/CalibPmtChannel.h"
#include "Geometry/IPMTParamSvc.h"

#include "loader/RangeFiller.hpp"

class CdSRangeFiller : public RangeFiller<CdFillerTag> {

public:

    CdSRangeFiller(const std::string& name);

    ~CdSRangeFiller() override = default;

    bool configure() override;

    std::size_t size() override;

    FillingResult fill(JM::EvtNavigator* nav) override;

protected:

    double m_res_3inch;

    IPMTParamSvc* m_pmt_svc;

    unsigned int m_nb_lpmts;
    
    bool loadGeom() override;
    bool loadCol(const std::list<JM::CalibPmtChannel*>& clb_list);

};

#endif // RECMUONALG_LOADER_CD_CDSRANGEFILLER_HPP_