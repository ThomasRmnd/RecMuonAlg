/*=============================================================================
#
# Author: ZHANG Kun - zhangkun@ihep.ac.cn, Diru Wu - wudr@ihep.ac.cn, RAYMOND Thomas - thomas.raymond@iphc.cnrs.fr
# Last modified: 2024-MM-DD HH:MM
# Filename:	RecMuonAlg.cc
# Description: 
=============================================================================*/

#include "RecMuonAlg.hpp"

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
	m_evt_idx{0u}
{
	declProp("RecTool", m_rec_tool_name);
	declProp("Pmt20inchTimeReso", m_sigma_pmt_20inch = 8.0);
	declProp("Pmt3inchTimeReso", m_sigma_pmt_3inch = 15.0);
	declProp("PmtWPTimeReso", m_sigma_pmt_wp = 20.0);
	declProp("PmtTTTimeReso", m_sigma_pmt_tt = 2.0); // TODO: Find the correct value for TT
	declProp("Use20inchPMT", m_use_20inch = true);
	declProp("Use3inchPMT", m_use_3inch = true);
	declProp("ChosenDetectors", m_chosen_detectors = 0b111); // = 7
	declProp("UseJointLoader", m_use_joint_loader = false);
    declProp("LoaderTimeWindow", m_loader_time_window =  {-350.0, 350.0});
}

bool RecMuonAlg::initialize() {
	m_params.set("Pmt20inchTimeReso", m_sigma_pmt_20inch);
	m_params.set("Pmt3inchTimeReso", m_sigma_pmt_3inch);
    m_params.set("PmtWPTimeReso", m_sigma_pmt_wp);
    m_params.set("PmtTTTimeReso", m_sigma_pmt_tt);

	if (!initBufSvc()) return false;
	if (!initGeomSvc()) return false;
    if (!initLoader()) return false;
	if (!initRecTool()) return false;

	LogInfo  << objName() << " initialized successfully\n"; 
	return true;
}

bool RecMuonAlg::initBufSvc() {
	SniperDataPtr<JM::NavBuffer> bufptr(getParent(), "/Event");
	if (bufptr.invalid() ) {
        LogError << "Cannot get the NavBuffer at /Event\n";
        return false;
	}
	m_buf = bufptr.data();
	return true; 
}

bool RecMuonAlg::initGeomSvc() {
	SniperPtr<IRecGeomSvc> geomsvc(getParent(), "RecGeomSvc");
    if (geomsvc.invalid()) {
        LogError << "Cannot get the RecGeomSvc\n";
        return false;
    }
    m_geom_svc = geomsvc.data();

    SniperPtr<IPMTParamSvc> pmtsvc(*getRoot(), "PMTParamSvc");
    if (pmtsvc.invalid()) {
        LogError << "Cannot get the PMTParamSvc\n";
        return false;
    }
    m_pmt_svc = pmtsvc.data();

    SniperPtr<ITTGeomSvc> ttsvc(getParent(), "TTGeomSvc");
    if (ttsvc.invalid()) {
        LogError << "Cannot get the TTGeomSvc\n";
        return false;
    }
    m_tt_svc = ttsvc.data();
    return true;
}

bool RecMuonAlg::initLoader() {
    std::shared_ptr<RangeFiller<CdGeom>> cd_filler = nullptr;
	std::shared_ptr<RangeFiller<WpGeom>> wp_filler = nullptr;
	std::shared_ptr<RangeFiller<TtGeom>> tt_filler = nullptr;

    DetectorType chosen_detector_type = static_cast<DetectorType>(m_chosen_detectors);

	if ( (chosen_detector_type & DetectorType::CD) == DetectorType::CD ) {
		if (m_use_20inch && m_use_3inch) 
			cd_filler = std::make_shared<CdRangeFiller>("CdRangeFiller", m_sigma_pmt_20inch, m_sigma_pmt_3inch, &m_pmt_svc);
		else if (m_use_20inch)
			cd_filler = std::make_shared<CdLRangeFiller>("CdLRangeFiller", m_sigma_pmt_20inch, &m_pmt_svc);
		else if (m_use_3inch) 
			cd_filler = std::make_shared<CdSRangeFiller>("CdSRangeFiller", m_sigma_pmt_3inch, &m_pmt_svc);
		// else cd_filler = nullptr;
	}
	if ( (chosen_detector_type & DetectorType::WP) == DetectorType::WP ) {
		wp_filler = std::make_shared<WpRangeFiller>("WpRangeFiller", m_sigma_pmt_wp);
	}
	if ( (chosen_detector_type & DetectorType::TT) == DetectorType::TT ) {
		tt_filler = std::make_shared<TtRangeFiller>("TtRangeFiller", m_sigma_pmt_tt, &m_tt_svc);
	}

    if (m_use_joint_loader)
        m_loader = std::make_unique<JointLoader>("JointLoader", &m_geom_svc, &m_pmt_table, m_loader_time_window, cd_filler, wp_filler, tt_filler);
	else
        m_loader = std::make_unique<BasicLoader>("BasicLoader", &m_geom_svc, &m_pmt_table, cd_filler, wp_filler, tt_filler);

	if (!m_loader) {
		LogError << "Failed to create loader\n";
		return false;
	}
	
    return m_loader->initialize();
}

bool RecMuonAlg::initRecTool(){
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
	LogInfo << "---------- Processing event by RecMuonAlg: " << ++m_evt_idx << " ----------\n";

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

	if (!m_rec_tool) return false;
	if (!(dynamic_cast<ToolBase*>(m_rec_tool))->finalize()) return false;

	LogInfo  << objName() << " finalized successfully\n"; 
	return true;
}