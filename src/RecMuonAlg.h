/*=============================================================================
#
# Author:           ZHANG Kun - zhangkun@ihep.ac.cn, Diru Wu - wudr@ihep.ac.cn
# Last modified:    2025-12-03, RAYMOND Thomas - thomas.raymond@iphc.cnrs.fr
# Filename:         RecMuonAlg.h
# Description: 
# 
=============================================================================*/

#ifndef RECMUON_RECMUONALG_H_
#define RECMUON_RECMUONALG_H_

#include "SniperKernel/AlgBase.h"

#include "EvtNavigator/NavBuffer.h"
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

    std::size_t m_ievt;
    
    JM::NavBuffer* m_buf;

    std::string m_input_edm_path;
    std::string m_output_edm_path;

    std::string m_loader_name;
    std::string m_cd_filler_name;
    std::string m_wp_filler_name;
    std::string m_tt_filler_name;

    Loader* m_loader;
    PmtTable m_pmt_table;
    Params m_params; // set of parameters' key/value

    std::string m_rec_tool_name; 
    IRecMuonTool* m_rec_tool;

    bool initBufSvc(); 
    bool initLoaderTool();
    bool initRecTool();

};

#endif // RECMUON_RECMUONALG_H_