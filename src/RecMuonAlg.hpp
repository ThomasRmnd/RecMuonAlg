/*=============================================================================
#
# Author: ZHANG Kun - zhangkun@ihep.ac.cn, Diru Wu - wudr@ihep.ac.cn
# Last modified: 2024-MM-DD HH:MM
# Filename:	RecMuonAlg.hpp
# Description: 
#
=============================================================================*/

#ifndef RECMUONALG_RECMUONALG_HPP_
#define RECMUONALG_RECMUONALG_HPP_

#include <memory>
#include <string>
#include <vector>

#include "SniperKernel/AlgBase.h"

#include "EvtNavigator/NavBuffer.h"
#include "Geometry/IPMTParamSvc.h"
#include "Geometry/IRecGeomSvc.hh"
#include "Geometry/ITTGeomSvc.hh"
#include "RecTools/IRecMuonTool.h"
#include "RecTools/Params.h"
#include "RecTools/PmtProp.h"

#include "loader/Loader.hpp"

class RecMuonAlg : public AlgBase {
	
public:  

	RecMuonAlg(const std::string& name);
	
	~RecMuonAlg() override = default;

	bool initialize() override;
	bool execute() override;
	bool finalize() override;


private:

	std::size_t m_evt_idx;
	
	JM::NavBuffer* m_buf;

	// Geometry

	IRecGeomSvc* m_geom_svc;
	IPMTParamSvc* m_pmt_svc;
	ITTGeomSvc* m_tt_svc;

	// Loader

	std::unique_ptr<Loader> m_loader;

	// Reconstruction tool

	std::string m_rec_tool_name; 
	IRecMuonTool* m_rec_tool; 

	Params m_params; // set of parameters' key/value
	PmtTable m_pmt_table;

	// Properties

	double m_sigma_pmt_20inch;
	double m_sigma_pmt_3inch;
	double m_sigma_pmt_wp;
	double m_sigma_pmt_tt;

	bool m_use_20inch;
	bool m_use_3inch;

	int m_chosen_detectors;

	bool m_use_joint_loader;
	std::pair<double, double> m_loader_time_window;

	bool initBufSvc(); 
	bool initGeomSvc();
	bool initLoader();
	bool initRecTool();

};

#endif // RECMUONALG_RECMUONALG_HPP_
