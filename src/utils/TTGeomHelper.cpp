#include "utils/TTGeomHelper.hpp"

#include <fstream>
#include <sstream>

#include "SniperKernel/SniperLog.h"

#include "DataPathHelper/Path.hh"

TTGeomHelper::TTGeomHelper(const std::string& filename) :
    m_filename{filename}
{}

bool TTGeomHelper::fill() {
    m_pos.clear();
    m_id2idx.clear();
    m_pos.reserve(3 * 7 * 3 * 16 * 64);
    m_id2idx.reserve(3 * 7 * 3 * 16 * 64);
    std::string filename = JUNO::Path::resolve(m_filename);
    std::ifstream in(filename);
    if (!in.is_open()) {
        LogError << "Cannot open file " << filename << " to load TT positions\n";
        return false;
    }
    std::string line;
    unsigned int id;
    double x, y, z;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        std::stringstream ss(line);
        if (ss >> id >> x >> y >> z) {
            std::ptrdiff_t idx = static_cast<ptrdiff_t>(m_pos.size());
            m_pos.emplace_back(id, TVector3(x, y, z + 26452.0));
            m_id2idx[id] = idx;
        } 
        else {
            LogWarn << "Skipping malformed line: " << line << "\n";
        }
    }
    if (m_pos.empty()) {
        LogError << "No TT positions were successfully loaded from " << filename << "\n";
        return false;
    }
    return true;
}

std::ptrdiff_t TTGeomHelper::index(const Identifier& id) const {
    map_type::const_iterator it = m_id2idx.find(id.getValue());
    if (it == m_id2idx.end()) {
        return -1;
    }
    return it->second;
}

const TVector3& TTGeomHelper::position(const Identifier& id) const { 
    return m_pos[index(id)].second;
}