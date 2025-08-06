/*=============================================================================
#
# Author: 			ZHANG Kun - zhangkun@ihep.ac.cn, Diru Wu - wudr@ihep.ac.cn
# Last modified:	2025-08-01, RAYMOND Thomas - thomas.raymond@iphc.cnrs.fr
# Filename:			RecMuonAlg.h
# Description: 
#
=============================================================================*/

#ifndef RECMUON_RECMUONALG_H_
#define RECMUON_RECMUONALG_H_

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

    std::size_t m_iEvt;
    
    JM::NavBuffer* m_buf;

    // Geometry

    IRecGeomSvc* m_rgSvc;
    ITTGeomSvc* m_ttgSvc;

    // Loader

    std::unique_ptr<Loader> m_loader;

    // Reconstruction tool

    std::string m_recToolName; 
    IRecMuonTool* m_recTool; 

    Params m_params; // set of parameters' key/value
    PmtTable m_pmtTable;

    // Properties

    double m_sigmaPmt20inch;
    double m_sigmaPmt3inch;
    double m_sigmaPmtTt;

    bool m_flagUse20inch;
    bool m_flagUse3inch;
    int m_chosenDetectors;

    bool m_useJointLoader;
    std::pair<double, double> m_loaderTimeWindow;

    // Methods

    bool initBufSvc(); 
    bool initGeomSvc();
    bool initLoader();
    bool initRecTool();

};

#endif // RECMUON_RECMUONALG_H_
