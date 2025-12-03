#ifndef RECMUONALG_LOADER_RANGEFILLER_HPP_
#define RECMUONALG_LOADER_RANGEFILLER_HPP_

#include "SniperKernel/ToolBase.h"

#include "SniperKernel/SniperPtr.h"
#include "SniperKernel/SniperLog.h"

#include "EvtNavigator/NavBuffer.h"
#include "RecTools/PmtProp.h"

struct FillerTag {};

struct CdFillerTag : public FillerTag {};
struct WpFillerTag : public FillerTag {};
struct TtFillerTag : public FillerTag {};

struct FillingResult {

    bool ok = true; // Loaded with no errors
    std::size_t count = 0ul; // Number of PMTs loaded

};

/**
 * @class RangeFiller
 * @tparam _FillerTag The geometry tag, which defines the detector type.
 * 
 * @brief Base class used to manage a range of the PMT table. 
 * 
 * To correctly initialize this class:
 * 1. Configure with `configure`.
 * 2. Get the number of PMTs with `size`.
 * 3. Set the range with `setRange`.
 * 4. Initialize with `initialize`.
 * 5. Use fill for each event
 * 
 * It processes `EvtNavigator` to fill the range of PMT.
 */
template <typename _FillerTag>
class RangeFiller : public ToolBase {

    static_assert(std::is_base_of<FillerTag, _FillerTag>::value, "Tag must be derived from FillerTag");

public:

    using ToolBase::ToolBase;

    virtual ~RangeFiller() = default;

    virtual bool initialize() override {
        if (!checkRange()) return false;
        if (!loadGeom()) return false;
        return true;
    }

    // Configure the RangeFiller. Example: retrieve the geometry, etc.
    virtual bool configure() = 0;
    
    // Get the size of the PMT table. This method need to be called after setGeom.
    virtual std::size_t size() = 0;
    
    // Set the range.
    void setRange(PmtTable::iterator first, PmtTable::iterator last) {
        m_first = first;
        m_last = last;
        m_range_set = true;
    }

    virtual FillingResult fill(JM::EvtNavigator* nav) = 0;

protected:

    PmtTable::iterator m_first;
    PmtTable::iterator m_last;
    bool m_range_set = false;

    bool checkRange() {
        if (!m_range_set) {
            LogError << "Range has not been set\n";
            return false;
        }
        return true;
    }

    virtual bool loadGeom() = 0;

    template<typename _Svc>
    _Svc* getSvc(const char* name) {
        return SniperPtr<_Svc>(getParent(), name).data();
        SniperPtr<_Svc> svc(getParent(), name);
        if (svc.invalid()) {
            LogError << "Cannot retrieve " << name << '\n';
        }
        return svc.data();
    }

};


#endif // RECMUONALG_LOADER_RANGEFILLER_HPP_