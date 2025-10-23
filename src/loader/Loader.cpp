#include "loader/Loader.hpp"

#include "SniperKernel/SniperLog.h"
#include "SniperKernel/SniperPtr.h"

#include "loader/cd/CdRangeFiller.hpp"
#include "loader/cd/CdLRangeFiller.hpp"
#include "loader/cd/CdSRangeFiller.hpp"
#include "loader/tt/TtRangeFiller.hpp"
#include "loader/wp/WpRangeFiller.hpp"
#include "utils/DetectorType.hpp"

Loader::Loader(const std::string& name) :
    ToolBase{name}
{
    declProp("Pmt3inchTimeReso", m_sigma_pmt_3inch = 1.0);
    declProp("Pmt20inchTimeReso", m_sigma_pmt_20inch = 8.0);
    declProp("PmtTTTimeReso", m_sigma_pmt_tt = 2.0); // TODO: The sigma is not true, a placeholder
    declProp("Use3inchPMT", m_use_3inch = true);
    declProp("Use20inchPMT", m_use_20inch = true);
    declProp("ChosenDetectors", m_chosen_detectors = 0b111);
    declProp("UseJointLoader", m_use_joint_loader = false);
}

bool Loader::configure(PmtTable* pmt_table) {
    m_pmt_table = pmt_table;
    return true;
}

bool Loader::initialize() {
    if (!initGeomSvc()) return false;
    if (!initRangeFiller()) return false;
    if (!constructTable()) return false;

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

bool Loader::initGeomSvc() {
    SniperPtr<IRecGeomSvc> rg_svc(getParent(), "RecGeomSvc");
    if (rg_svc.invalid()) {
        LogError << "Cannot get IRecGeomSvc instance!\n";
        return false;
    }
    m_rg_svc = rg_svc.data();

    SniperPtr<IPMTParamSvc> pmt_svc(getParent(), "PMTParamSvc");
    if (pmt_svc.invalid()) {
        LogError << "Cannot get IPMTParamSvc instance!\n";
        return false;
    }
    m_pmt_svc = pmt_svc.data();

    SniperPtr<ITTGeomSvc> ttg_svc(getParent(), "TTGeomSvc");
    if (ttg_svc.invalid()) {
        LogError << "Cannot get ITTGeomSvc instance!\n";
        return false;
    }
    m_ttg_svc = ttg_svc.data();
}

bool Loader::initRangeFiller() {
    DetectorType chosen_detector_type = static_cast<DetectorType>(m_chosen_detectors);

    if ( (chosen_detector_type & DetectorType::CD) == DetectorType::CD ) {
        if (m_use_20inch && m_use_3inch) {
            m_cd_filler = std::make_unique<CdRangeFiller>("CdRangeFiller", m_sigma_pmt_20inch, m_sigma_pmt_3inch);
        }
        else if (m_use_20inch) {
            m_cd_filler = std::make_unique<CdLRangeFiller>("CdLRangeFiller", m_sigma_pmt_20inch);
        }
        else if (m_use_3inch) {
            m_cd_filler = std::make_unique<CdSRangeFiller>("CdSRangeFiller", m_sigma_pmt_3inch);
        }
        else {
            LogError << "No PMT type selected for CD loading!\n";
            return false;
        }
    }
    if ( (chosen_detector_type & DetectorType::WP) == DetectorType::WP ) {
        m_wp_filler = std::make_unique<WpRangeFiller>("WpRangeFiller", m_sigma_pmt_20inch);
    }
    if ( (chosen_detector_type & DetectorType::TT) == DetectorType::TT ) {
        m_tt_filler = std::make_unique<TtRangeFiller>("TtRangeFiller", m_sigma_pmt_tt, m_ttg_svc);
    }

    if (!m_cd_filler && !m_wp_filler && !m_tt_filler) {
        LogError << "No detector type selected for loading!\n";
        return false;
    }
    return true;
}

bool Loader::constructTable() {
    if (!m_pmt_table) {
        LogError << "PMT table has not been configured!\n";
        return false;
    }

    std::size_t n_cd = 0ul, n_wp = 0ul, n_tt = 0ul;
    if (m_cd_filler) {
        m_cd_filler->setGeom(m_rg_svc->getCdGeom());
        n_cd = m_cd_filler->size();
    }
    if (m_wp_filler) {
        m_wp_filler->setGeom(m_rg_svc->getWpGeom());
        n_wp = m_wp_filler->size();
    }
    if (m_tt_filler) {
        m_tt_filler->setGeom(m_rg_svc->getTtGeom());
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
                ", table.end = " << &(*(m_pmt_table->end())) << std::endl;

    return true;
}

bool Loader::finalize() {
    if (m_cd_filler && !m_cd_filler->finalize()) return false;
    if (m_wp_filler && !m_wp_filler->finalize()) return false;
    if (m_tt_filler && !m_tt_filler->finalize()) return false;
    return true;
}

bool Loader::loadNav(JM::EvtNavigator* nav) {
    if (!nav) {
        LogError << "EvtNavigator pointer is null!\n";
        return false;
    }
    if (m_cd_filler && !m_cd_filler->fill(nav)) return false;
    if (m_wp_filler && !m_wp_filler->fill(nav)) return false;
    if (m_tt_filler && !m_tt_filler->fill(nav)) return false;
    return true;
}

void Loader::unload() {
    for (PmtProp& pmt : *m_pmt_table) {
        pmt.used = false;
    }
}