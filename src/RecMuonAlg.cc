/*=============================================================================
#
# Author:           ZHANG Kun - zhangkun@ihep.ac.cn, Diru Wu - wudr@ihep.ac.cn
# Last modified:    2025-12-03, RAYMOND Thomas - thomas.raymond@iphc.cnrs.fr
# Filename:         RecMuonAlg.cc
# Description: 
# 
=============================================================================*/

#include "RecMuonAlg.h"

#include <memory>

#include "SniperKernel/AlgFactory.h"
#include "SniperKernel/SniperLog.h"

#include "EDMPath/EDMPath.hh"
#include "Event/CdTrackRecHeader.h"
// #include "Event/TtRecHeader.h"
// #include "Event/WpRecHeader.h"
#include "EvtNavigator/EvtNavHelper.h"

DECLARE_ALGORITHM(RecMuonAlg); 

RecMuonAlg::RecMuonAlg(const std::string& name) : 
    AlgBase{name},
    m_ievt{0u}
{
    declProp("InputEDMPath", m_input_edm_path = JM::Calib::CdLpmt::Path); // TODO: parse it to the cd loader
    declProp("OutputEDMPath", m_output_edm_path = JM::Rec::CdTrack::Path);
    declProp("Loader", m_loader_name);
    declProp("CdFiller", m_cd_filler_name);
    declProp("WpFiller", m_wp_filler_name);
    declProp("TtFiller", m_tt_filler_name);
    declProp("RecTool", m_rec_tool_name);
}

bool RecMuonAlg::initialize() {
    if (!initBufSvc()) return false;
    if (!initLoaderTool()) return false;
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

bool RecMuonAlg::initLoaderTool() {
    m_loader = tool<Loader>(m_loader_name);
    if (!m_loader) {
        LogError << "Failed to retrieve reconstruction tool named " << m_loader_name << '\n';
        return false;
    }
    RangeFiller<CdFillerTag>* cd_filler = tool<RangeFiller<CdFillerTag>>(m_cd_filler_name);
    RangeFiller<WpFillerTag>* wp_filler = tool<RangeFiller<WpFillerTag>>(m_wp_filler_name);
    RangeFiller<TtFillerTag>* tt_filler = tool<RangeFiller<TtFillerTag>>(m_tt_filler_name);
    
    if (!m_loader->configure(&m_pmt_table, cd_filler, wp_filler, tt_filler)) return false;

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

    LoadingResult res = m_loader->load(m_buf);
    if (!res.ok) return false;

    LogInfo << "Number of PMTs in CD used: " << res.cd_count << '\n';
    LogInfo << "Number of PMTs in WP used: " << res.wp_count << '\n';
    LogInfo << "Number of PMTs in TT used: " << res.tt_count << '\n';

    RecTrks trks;
    if (!m_rec_tool->reconstruct(&trks)) {
        LogInfo << "Failed to execute the reconstruction tool. Ignoring\n";
        return true;
    }

    if (!trks.size()) {
        LogInfo << "No track reconstructed\n";
        return true;
    }

    bool cd_used = res.cd_count > 0ul;
    bool wp_used = res.wp_count > 0ul;
    bool tt_used = res.tt_count > 0ul;

    JM::CdTrackRecHeader* hdr = JM::getHeaderObject<JM::CdTrackRecHeader>(nav, m_output_edm_path);
    if (hdr) {
        LogError << "The output EDM path already exists: " << m_output_edm_path << '\n';
        return false;
    }

    JM::CdTrackRecEvt* cd_evt = cd_used ? new JM::CdTrackRecEvt() : nullptr;
    
    // TODO: Need to discuss about WpRecEvt and TtRecEvt
    // JM::WpRecEvt* wp_evt = wp_used ? new JM::WpRecEvt() : nullptr;
    // JM::TtRecEvt* tt_evt = tt_used ? new JM::TtRecEvt() : nullptr;
    
    for (int k = 0; k < trks.size(); ++k) {
        TVector3 ipos{trks.getStart(k)};
        TVector3 fpos{trks.getEnd(k)};
        TVector3 dir{(fpos - ipos).Unit()};
        double itime = trks.getITime(k);
        double ftime = trks.getOTime(k);
        float npe = static_cast<float>(trks.getNPE(k));
        float quality = static_cast<float>(trks.getQuality(k));

        CLHEP::HepLorentzVector ilvec{ipos.x(), ipos.y(), ipos.z(), itime};
        CLHEP::HepLorentzVector flvec{fpos.x(), fpos.y(), fpos.z(), ftime};

        if (cd_used) {
            JM::RecTrack* trk = new JM::RecTrack(ilvec, flvec);
            trk->setQuality(quality);
            trk->setPESum(npe);
            cd_evt->addTrack(trk);
        }
        // if (wp_used) {
        //     JM::RecTrack* trk = new JM::RecTrack(ilvec, flvec);
        //     trk->setQuality(quality);
        //     trk->setPESum(npe);
        //     wp_evt->addTrack(trk);
        // }
        // if (tt_used) {
        //     float coeffs[6] = {
        //         static_cast<float>(ipos.x()), static_cast<float>(ipos.y()), static_cast<float>(ipos.z()),
        //         static_cast<float>(dir.x()), static_cast<float>(dir.y()), static_cast<float>(dir.z())
        //     };
        //     tt_evt->addTrack(2, coeffs, quality);
        //     tt_evt->addPoint(static_cast<float>(ipos.x()), static_cast<float>(ipos.y()), static_cast<float>(ipos.z()));
        //     tt_evt->addPoint(static_cast<float>(fpos.x()), static_cast<float>(fpos.y()), static_cast<float>(fpos.z()));
        // }
    }

    if (cd_used) {
        JM::CdTrackRecHeader* cd_hdr = new JM::CdTrackRecHeader();
        cd_hdr->setEvent(cd_evt);
        JM::addHeaderObject(nav, cd_hdr, m_output_edm_path);
    }
    // if (wp_used) {
    //     JM::WpRecHeader* wp_hdr = new JM::WpRecHeader();
    //     wp_hdr->setEvent(wp_evt);
    //     JM::addHeaderObject(nav, wp_hdr);
    // }
    // if (tt_used) {
    //     JM::TtRecHeader* tt_hdr = new JM::TtRecHeader();
    //     tt_hdr->setEvent(tt_evt);
    //     JM::addHeaderObject(nav, tt_hdr);
    // }

    LogInfo << "Added the track reconstruction header\n";

    return true;
}

bool  RecMuonAlg::finalize() {
    if (m_loader && !m_loader->finalize()) return false;
    if (m_rec_tool && !(dynamic_cast<ToolBase*>(m_rec_tool))->finalize()) return false;

    LogInfo  << objName() << " finalized successfully\n"; 
    return true;
}