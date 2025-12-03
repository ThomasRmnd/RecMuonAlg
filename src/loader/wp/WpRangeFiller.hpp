#ifndef RECMUONALG_LOADER_WP_WPRANGEFILLER_HPP_
#define RECMUONALG_LOADER_WP_WPRANGEFILLER_HPP_

#include <list>

#include "Event/CalibPmtChannel.h"
#include "Geometry/IPMTParamSvc.h"

#include "loader/RangeFiller.hpp"

class WpRangeFiller : public RangeFiller<WpFillerTag> {

public:

    WpRangeFiller(const std::string& name);

    ~WpRangeFiller() override = default;

    bool configure() override;

    std::size_t size() override;

    FillingResult fill(JM::EvtNavigator* nav) override;

protected:

    double m_res_wp;

    IPMTParamSvc* m_pmt_svc;

    bool loadGeom() override;
    bool loadCol(const std::list<JM::CalibPmtChannel*>& clb_list);

};

#endif // RECMUONALG_LOADER_WP_WPRANGEFILLER_HPP_