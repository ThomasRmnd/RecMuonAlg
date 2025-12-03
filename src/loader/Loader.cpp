#include "loader/Loader.hpp"

#include "SniperKernel/SniperLog.h"
#include "SniperKernel/SniperPtr.h"

#include "loader/cd/CdLRangeFiller.hpp"
#include "loader/cd/CdRangeFiller.hpp"
#include "loader/cd/CdSRangeFiller.hpp"
#include "loader/tt/TtRangeFiller.hpp"
#include "loader/wp/WpRangeFiller.hpp"
#include "utils/DetectorType.hpp"

Loader::Loader(const std::string& name) :
    ToolBase{name}
{}

bool Loader::configure(PmtTable* pmt_table, RangeFiller<CdFillerTag>* cd_filler, RangeFiller<WpFillerTag>* wp_filler, RangeFiller<TtFillerTag>* tt_filler) {
    m_pmt_table = pmt_table;
    m_cd_filler = cd_filler;
    m_wp_filler = wp_filler;
    m_tt_filler = tt_filler;
    return true;
}

bool Loader::initialize() {
    if (!m_pmt_table) {
        LogError << "PMT table has not been configured\n";
        return false;
    }

    std::size_t n_cd = 0ul, n_wp = 0ul, n_tt = 0ul;
    if (m_cd_filler) {
        m_cd_filler->configure();
        n_cd = m_cd_filler->size();
    }
    if (m_wp_filler) {
        m_wp_filler->configure();
        n_wp = m_wp_filler->size();
    }
    if (m_tt_filler) {
        m_tt_filler->configure();
        n_tt = m_tt_filler->size();
    }

    LogInfo << "Currently loading: " << n_cd << " CD PMTs, " << n_wp << " WP PMTs, " << n_tt << " TT channels\n";

    m_pmt_table->resize(n_cd + n_wp + n_tt);

    m_cd_it = m_pmt_table->begin(); // always at beginning whether CD is loaded or not
    m_wp_it = m_cd_it + n_cd;
    m_tt_it = m_wp_it + n_wp;

    LogDebug << "table.begin = " << &(*(m_pmt_table->begin())) << 
                ", cd_it = " << &(*m_cd_it) << 
                ", wp_it = " << &(*m_wp_it) << 
                ", tt_it = " << &(*m_tt_it) << 
                ", table.end = " << &(*(m_pmt_table->end())) << '\n';

    if (m_cd_filler) {
        m_cd_filler->setRange(m_cd_it, m_wp_it);
        if (!m_cd_filler->initialize()) return false;
    }
    if (m_wp_filler) {
        m_wp_filler->setRange(m_wp_it, m_tt_it);
        if (!m_wp_filler->initialize()) return false;
    }
    if (m_tt_filler) {
        m_tt_filler->setRange(m_tt_it, m_pmt_table->end());
        if (!m_tt_filler->initialize()) return false;
    }
    return true;
}

bool Loader::finalize() {
    if (m_cd_filler && !m_cd_filler->finalize()) return false;
    if (m_wp_filler && !m_wp_filler->finalize()) return false;
    if (m_tt_filler && !m_tt_filler->finalize()) return false;
    return true;
}

LoadingResult Loader::loadNav(JM::EvtNavigator* nav) {
    if (!nav) {
        LogError << "EvtNavigator is nullptr\n";
        return {false, 0, 0, 0};
    }

    LoadingResult res;

    if (m_cd_filler) {
        FillingResult cd = m_cd_filler->fill(nav);
        res.ok = cd.ok;
        res.cd_count = cd.count;
        if (!res.ok) return res;
    }
    if (m_wp_filler) {
        FillingResult wp = m_wp_filler->fill(nav);
        res.ok = wp.ok;
        res.wp_count = wp.count;
        if (!res.ok) return res;
    }
    if (m_tt_filler) {
        FillingResult tt = m_tt_filler->fill(nav);
        res.ok = tt.ok;
        res.tt_count = tt.count;
        if (!res.ok) return res;
    }

    return res;
}


void Loader::unload() {
    for (PmtProp& pmt : *m_pmt_table) {
        pmt.used = false;
    }
}