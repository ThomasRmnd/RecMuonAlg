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

DECLARE_ALGORITHM(RecMuonAlg); 

RecMuonAlg::RecMuonAlg(const std::string& name) : 
    AlgBase{name},
    m_ievt{0u}
{
    declProp("RecTool", m_rec_tool_name);
    declProp("Loader", m_loader_name);
}

bool RecMuonAlg::initialize() {
    if (!initBufSvc()) return false;
    if (!initLoader()) return false;
    if (!initRecTool()) return false;

    LogInfo  << objName() << " initialized successfully\n"; 
    return true;
}

bool RecMuonAlg::initBufSvc() {
    SniperDataPtr<JM::NavBuffer> nav_buf(getParent(), "/Event");
    if (nav_buf.invalid()) {
        LogError << "Cannot get the NavBuffer @ /Event\n";
        return false;
    }
    m_buf = nav_buf.data();
    return true; 
}

bool RecMuonAlg::initLoader() {
    m_loader = tool<Loader>(m_loader_name);
    if (!m_loader) {
        LogError << "Failed to retrieve loader tool named " << m_loader_name << '\n';
        return false;
    }
    if (!m_loader->configure(&m_pmt_table)) return false;
    
    return m_loader->initialize();
}

bool RecMuonAlg::initRecTool() {
    m_rec_tool = tool<IRecMuonTool>(m_rec_tool_name);
    if (!m_rec_tool) {
        LogError << "Failed to retrieve reconstruction tool named " << m_rec_tool_name << '\n';
        return false;
    }
    if (!m_rec_tool->configure(&m_params, &m_pmt_table)) return false;
    // if (!m_rec_tool->initialize()) return false;
    return true;
}

bool RecMuonAlg::execute() {
    LogInfo << "---------- Processing event by RecMuonAlg: " << ++m_ievt << " ----------\n";
    JM::EvtNavigator* nav = m_buf->curEvt();
    if (!nav) {
        LogError << "No EvtNavigator in this event\n";
        return false;
    }
    LogInfo << "TimeStamp: " << nav->TimeStamp() << '\n';

    if (!m_loader->load(m_buf)) return false;

    std::size_t n_cd_used = 0ul, n_wp_used = 0ul, n_tt_used = 0ul;
    for (PmtProp& pmt : m_pmt_table) {
        if (!pmt.used) continue;
        if (pmt.loc == 1) ++n_cd_used;
        else if (pmt.loc == 2) ++n_wp_used;
        else if (pmt.loc == 3) ++n_tt_used;
    }

    LogInfo << "Number of PMTs in CD used: " << n_cd_used << '\n';
    LogInfo << "Number of PMTs in WP used: " << n_wp_used << '\n';
    LogInfo << "Number of PMTs in TT used: " << n_tt_used << '\n';

    RecTrks* trks = new RecTrks();
    if (!m_rec_tool->reconstruct(trks)) {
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
    if (m_loader && !m_loader->finalize()) return false;
    if (m_rec_tool && !(dynamic_cast<ToolBase*>(m_rec_tool))->finalize()) return false;

    LogInfo  << objName() << " finalized successfully\n"; 
    return true;
}