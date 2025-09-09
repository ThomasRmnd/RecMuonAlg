/*=============================================================================
#
# Author: ZHANG Kun - zhangkun@ihep.ac.cn, Diru Wu - wudr@ihep.ac.cn
# Last modified:    2024-08-01, RAYMOND Thomas - thomas.raymond@iphc.cnrs.fr
# Filename:        RecMuonAlg.cc
# Description: 
=============================================================================*/

#include "RecMuonAlg.h"

#include "SniperKernel/AlgFactory.h"
#include "SniperKernel/SniperLog.h"

#include "Event/CdTrackRecHeader.h"
#include "Event/TtRecHeader.h"
#include "Event/WpRecHeader.h"
#include "EvtNavigator/EvtNavHelper.h"

#include "loader/BasicLoader.hpp"
#include "loader/JointLoader.hpp"
#include "loader/cd/CdRangeFiller.hpp"
#include "loader/cd/CdLRangeFiller.hpp"
#include "loader/cd/CdSRangeFiller.hpp"
#include "loader/tt/TtRangeFiller.hpp"
#include "loader/wp/WpRangeFiller.hpp"
#include "utils/DetectorType.hpp"

DECLARE_ALGORITHM(RecMuonAlg); 

RecMuonAlg::RecMuonAlg(const std::string& name) : 
    AlgBase{name},
    m_iEvt{0u}
{
    declProp("RecTool", m_recToolName);
    declProp("Pmt3inchTimeReso", m_sigmaPmt3inch = 1.0);
    declProp("Pmt20inchTimeReso", m_sigmaPmt20inch = 8.0);
    declProp("PmtTTTimeReso", m_sigmaPmtTt = 2.0); // The sigma is not true, a placeholder
    declProp("Use3inchPMT", m_flagUse3inch = true);
    declProp("Use20inchPMT", m_flagUse20inch = true);
    declProp("ChosenDetectors", m_chosenDetectors = 0b111);
    declProp("UseJointLoader", m_useJointLoader = false);
    declProp("LoaderTimeWindow", m_loaderTimeWindow = {-350.0, 350.0});
}

bool RecMuonAlg::initialize() {
    m_params.set("Pmt20inchTimeReso", m_sigmaPmt20inch);
    m_params.set("Pmt3inchTimeReso", m_sigmaPmt3inch);
    m_params.set("PmtTTTimeReso", m_sigmaPmtTt);

    if (!initBufSvc()) return false;
    if (!initGeomSvc()) return false;
    if (!initLoader()) return false;
    if (!initRecTool()) return false;

    LogInfo  << objName() << " initialized successfully\n"; 
    return true;
}

bool RecMuonAlg::initBufSvc() {
    SniperDataPtr<JM::NavBuffer> navBuf(getParent(), "/Event");
    if (navBuf.invalid()) {
        LogError << "Cannot get the NavBuffer @ /Event\n";
        return false;
    }
    m_buf = navBuf.data();
    return true; 
}

bool RecMuonAlg::initGeomSvc() {
    SniperPtr<IRecGeomSvc> rgSvc(getParent(), "RecGeomSvc");
    if (rgSvc.invalid()) {
        LogError << "Failed to get RecGeomSvc instance!\n";
        return false;
    }
    m_rgSvc = rgSvc.data();

    SniperPtr<ITTGeomSvc> ttgSvc(getParent(), "TTGeomSvc");
    if (ttgSvc.invalid()) {
        LogError << "Cannot get the TTGeomSvc\n";
        return false;
    }
    m_ttgSvc = ttgSvc.data();
    return true;
}

bool RecMuonAlg::initLoader() {
    std::shared_ptr<RangeFiller<CdGeom>> cd_filler = nullptr;
    std::shared_ptr<RangeFiller<WpGeom>> wp_filler = nullptr;
    std::shared_ptr<RangeFiller<TtGeom>> tt_filler = nullptr;

    DetectorType chosen_detector_type = static_cast<DetectorType>(m_chosenDetectors);

    if ( (chosen_detector_type & DetectorType::CD) == DetectorType::CD ) {
        if (m_flagUse20inch && m_flagUse3inch) 
            cd_filler = std::make_shared<CdRangeFiller>("CdRangeFiller", m_sigmaPmt20inch, m_sigmaPmt3inch);
        else if (m_flagUse20inch)
            cd_filler = std::make_shared<CdLRangeFiller>("CdLRangeFiller", m_sigmaPmt20inch);
        else if (m_flagUse3inch) 
            cd_filler = std::make_shared<CdSRangeFiller>("CdSRangeFiller", m_sigmaPmt3inch);
        // else cd_filler = nullptr;
    }
    if ( (chosen_detector_type & DetectorType::WP) == DetectorType::WP ) {
        wp_filler = std::make_shared<WpRangeFiller>("WpRangeFiller", m_sigmaPmt20inch);
    }
    if ( (chosen_detector_type & DetectorType::TT) == DetectorType::TT ) {
        tt_filler = std::make_shared<TtRangeFiller>("TtRangeFiller", m_sigmaPmtTt, m_ttgSvc);
    }

    if (m_useJointLoader)
        m_loader = std::make_unique<JointLoader>("JointLoader", &m_pmtTable, m_loaderTimeWindow, cd_filler, wp_filler, tt_filler, m_rgSvc);
    else
        m_loader = std::make_unique<BasicLoader>("BasicLoader", &m_pmtTable, cd_filler, wp_filler, tt_filler, m_rgSvc);

    if (!m_loader) {
        LogError << "Failed to create loader\n";
        return false;
    }
    
    return m_loader->initialize();
}

bool RecMuonAlg::initRecTool() {
    m_recTool = tool<IRecMuonTool>(m_recToolName);
    if (!m_recTool) {
        LogError << "Failed to retrieve reconstruction tool named " << m_recToolName << '\n';
        return false;
    }
    if (!m_recTool->configure(&m_params, &m_pmtTable)) return false;
    // if (!m_recTool->initialize()) return false;
    return true;
}

bool RecMuonAlg::execute() {
    LogInfo << "---------- Processing event by RecMuonAlg: " << ++m_iEvt << " ----------\n";
    JM::EvtNavigator* nav = m_buf->curEvt();
    if (!nav) {
        LogError << "No EvtNavigator in this event\n";
        return false;
    }
    LogInfo << "TimeStamp: " << nav->TimeStamp() << '\n';

    if (!m_loader->load(m_buf)) return false;

    std::size_t n_cd_used = 0ul, n_wp_used = 0ul, n_tt_used = 0ul;
    for (PmtProp& pmt : m_pmtTable) {
        if (!pmt.used) continue;
        if (pmt.loc == 1) ++n_cd_used;
        else if (pmt.loc == 2) ++n_wp_used;
        else if (pmt.loc == 3) ++n_tt_used;
    }

    LogInfo << "Number of PMTs in CD used: " << n_cd_used << '\n';
    LogInfo << "Number of PMTs in WP used: " << n_wp_used << '\n';
    LogInfo << "Number of PMTs in TT used: " << n_tt_used << '\n';

    RecTrks* trks = new RecTrks();
    if (!m_recTool->reconstruct(trks)) {
        LogWarn << "Failed to execute the reconstruction tool\n";
        return true;
    }

    if (!trks->size()) {
        LogInfo << "No track reconstructed\n";
        return true;
    }

    JM::CdTrackRecHeader* cd_hdr = new JM::CdTrackRecHeader();
    JM::CdTrackRecEvt* cd_evt = new JM::CdTrackRecEvt();
    JM::WpRecHeader* wp_hdr = new JM::WpRecHeader();
    JM::WpRecEvt* wp_evt = new JM::WpRecEvt();
    JM::TtRecHeader* tt_hdr = new JM::TtRecHeader();
    JM::TtRecEvt* tt_evt = new JM::TtRecEvt();
    
    TVector3 ipos, opos;
    double itime, otime;
    CLHEP::HepLorentzVector ilvec, olvec;

    bool cd_used = (n_cd_used != 0ul);
    bool wp_used = (n_wp_used != 0ul);
    bool tt_used = (n_tt_used != 0ul);
    for (int i = 0; i < trks->size(); ++i) {
        ipos = trks->getStart(i);
        opos = trks->getEnd(i);
        itime = trks->getITime(i);
        otime = trks->getOTime(i);
        ilvec = CLHEP::HepLorentzVector(ipos.x(), ipos.y(), ipos.z(), itime);
        olvec = CLHEP::HepLorentzVector(opos.x(), opos.y(), opos.z(), otime);

        if (cd_used) {
            JM::RecTrack* trk = new JM::RecTrack(ilvec, olvec);
            trk->setQuality(trks->getQuality(i));
            trk->setPESum(trks->getNPE(i));
            cd_evt->addTrack(trk);
        }
        if (wp_used) {
            JM::RecTrack* trk = new JM::RecTrack(ilvec, olvec);
            trk->setQuality(trks->getQuality(i));
            trk->setPESum(trks->getNPE(i));
            wp_evt->addTrack(trk);
        }
        if (tt_used) {
          float* coeffs = new float[6];
          tt_evt->addTrack(2, coeffs, trks->getQuality(i));
          tt_evt->addPoint(ipos.x(), ipos.y(), ipos.z());
          tt_evt->addPoint(opos.x(), opos.y(), opos.z());
        }
    }

    JM::EvtNavigator* nav = m_buf->curEvt();

    if (cd_used) {
        cd_hdr->setEvent(cd_evt);
        JM::addHeaderObject(nav, cd_hdr);
    }
    if (wp_used) {
        wp_hdr->setEvent(wp_evt);
        JM::addHeaderObject(nav, wp_hdr);
    }
    if (tt_used) {
        tt_hdr->setEvent(tt_evt);
        JM::addHeaderObject(nav, tt_hdr);
    }

    LogInfo << "Added the track reconstruction header\n";

    return true;
}

bool  RecMuonAlg::finalize() {
    if (!m_loader) return false;
    if (!m_loader->finalize()) return false;

    if (!m_recTool) return false;
    if (!(dynamic_cast<ToolBase*>(m_recTool))->finalize()) return false;

    LogInfo  << objName() << " finalized successfully\n"; 
    return true;
}