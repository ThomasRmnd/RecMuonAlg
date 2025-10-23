#ifndef RECMUONALG_LOADER_LOADER_HPP_
#define RECMUONALG_LOADER_LOADER_HPP_

#include <memory>

#include "SniperKernel/ToolBase.h"

#include "EvtNavigator/NavBuffer.h"
#include "Geometry/IPMTParamSvc.h"
#include "Geometry/IRecGeomSvc.hh"
#include "Geometry/ITTGeomSvc.hh"
#include "RecTools/PmtProp.h"

#include "loader/RangeFiller.hpp"

/**
 * @class Loader
 * 
 * @brief Base class for PMT table loaders.
 * 
 * It processes `NavBuffer` and fills the corresponding range(s) of PMT using `RangeFiller` for
 * each detector type (CD, WP and TT).
 */
class Loader : public ToolBase {

public:

    Loader(const std::string& name);

    virtual ~Loader() = default;

    bool configure(
        PmtTable* pmt_table
    );

    bool initialize() override;
    bool finalize() override;

    virtual bool load(JM::NavBuffer* buf) = 0;

protected:

    // Geometry

    IPMTParamSvc* m_pmt_svc = nullptr;
    IRecGeomSvc* m_rg_svc = nullptr;
    ITTGeomSvc* m_ttg_svc = nullptr;

    // PMT table and fillers

    PmtTable* m_pmt_table = nullptr;

    std::unique_ptr<RangeFiller<CdGeom>> m_cd_filler;
    std::unique_ptr<RangeFiller<WpGeom>> m_wp_filler;
    std::unique_ptr<RangeFiller<TtGeom>> m_tt_filler;

    PmtTable::iterator m_cd_it;
    PmtTable::iterator m_wp_it;
    PmtTable::iterator m_tt_it;

    // Properties

    double m_sigma_pmt_20inch;
    double m_sigma_pmt_3inch;
    double m_sigma_pmt_tt;

    bool m_use_20inch;
    bool m_use_3inch;
    int m_chosen_detectors;

    bool m_use_joint_loader;

    bool initGeomSvc();
    bool initRangeFiller();
    bool constructTable();
    bool loadNav(JM::EvtNavigator* nav);
    void unload();

};

#endif // RECMUONALG_LOADER_LOADER_HPP_