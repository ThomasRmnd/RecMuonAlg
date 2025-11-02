#ifndef RECMUONALG_LOADER_TT_TTRANGEFILLER_HPP_
#define RECMUONALG_LOADER_TT_TTRANGEFILLER_HPP_

#include <list>

#include "Event/CalibTtChannel.h"
#include "Geometry/IRecGeomSvc.hh"
#include "Geometry/ITTGeomSvc.hh"

#include "loader/RangeFiller.hpp"

class TtRangeFiller : public RangeFiller<TtFillerTag> {

public:

    TtRangeFiller(const std::string& name);

    ~TtRangeFiller() override = default;

    bool configure() override;

    std::size_t size() override;

    bool fill(JM::EvtNavigator* nav) override;

protected:

    double m_res_tt;

    IRecGeomSvc* m_rg_svc;
    ITTGeomSvc* m_ttg_svc;

    bool loadGeom() override;
    bool loadCol(const std::list<JM::CalibTtChannel*>& clb_list);

};

#endif // RECMUONALG_LOADER_TT_TTRANGEFILLER_HPP_