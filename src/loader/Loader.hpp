#ifndef RECMUONALG_LOADER_LOADER_HPP_
#define RECMUONALG_LOADER_LOADER_HPP_

#include "SniperKernel/ToolBase.h"

#include "EvtNavigator/NavBuffer.h"
#include "RecTools/PmtProp.h"

#include "loader/RangeFiller.hpp"

struct LoadingResult {

    bool ok = true;
    std::size_t cd_count = 0ul;
    std::size_t wp_count = 0ul;
    std::size_t tt_count = 0ul;

};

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
        PmtTable* pmt_table,
        RangeFiller<CdFillerTag>* m_cd_filler,
        RangeFiller<WpFillerTag>* m_wp_filler,
        RangeFiller<TtFillerTag>* m_tt_filler

    );

    bool initialize() override;
    bool finalize() override;

    virtual LoadingResult load(JM::NavBuffer* buf) = 0;

protected:

    PmtTable* m_pmt_table = nullptr;

    RangeFiller<CdFillerTag>* m_cd_filler;
    RangeFiller<WpFillerTag>* m_wp_filler;
    RangeFiller<TtFillerTag>* m_tt_filler;

    PmtTable::iterator m_cd_it;
    PmtTable::iterator m_wp_it;
    PmtTable::iterator m_tt_it;

    LoadingResult loadNav(JM::EvtNavigator* nav);
    void unload();

};

#endif // RECMUONALG_LOADER_LOADER_HPP_