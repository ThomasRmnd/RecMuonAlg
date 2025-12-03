#ifndef RECMUONALG_LOADER_TT_TTRANGEFILLER_HPP_
#define RECMUONALG_LOADER_TT_TTRANGEFILLER_HPP_

#include <list>
#include <memory>

#include "Event/CalibTtChannel.h"

#include "loader/RangeFiller.hpp"
#include "utils/TTGeomHelper.hpp"

class TtRangeFiller : public RangeFiller<TtFillerTag> {

public:

    TtRangeFiller(const std::string& name);

    ~TtRangeFiller() override = default;

    bool configure() override;

    std::size_t size() override;

    FillingResult fill(JM::EvtNavigator* nav) override;

protected:

    double m_res_tt;

    std::string m_filename;
    std::unique_ptr<TTGeomHelper> m_ttg_hlpr;

    bool loadGeom() override;
    bool loadCol(const std::list<JM::CalibTtChannel*>& clb_list);

};

#endif // RECMUONALG_LOADER_TT_TTRANGEFILLER_HPP_