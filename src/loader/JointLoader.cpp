#include "loader/JointLoader.hpp"

#include "SniperKernel/SniperLog.h"
#include "SniperKernel/ToolFactory.h"

#include "EvtNavigator/EvtNavHelper.h"

DECLARE_TOOL(JointLoader);

JointLoader::JointLoader(const std::string& name) :
    Loader{name},
    m_cur_ts{0, 0},
    m_other_ts{0, 0},
    m_cur_type{DetectorType::UNKNOWN},
    m_other_type{DetectorType::UNKNOWN}
{
    declProp("TimeWindow", m_time_window);
}

LoadingResult JointLoader::load(JM::NavBuffer* buf) {
    if (!buf) {
        LogError << "NavBuffer is nullptr\n";
        return {false, 0ul, 0ul, 0ul};
    }
    JM::EvtNavigator* nav = buf->curEvt();
    if (!nav) {
        LogError << "Current EvtNavigator is nullptr\n";
        return {false, 0ul, 0ul, 0ul};
    }

    unloadPrev();

    m_cur_ts = TimeStamp{nav->TimeStamp().GetTimeSpec()};
    m_cur_type = getDetectorType(nav);
    if (m_cur_type == DetectorType::UNKNOWN) {
        LogInfo << "Unexpected entry type (" << nav->getDetectorType() << ") at " << m_cur_ts << ". Ignoring\n";
        return {false, 0ul, 0ul, 0ul};
    }

    LoadingResult res = loadNav(nav);
    if (!res.ok) return res;

    for (JM::NavBuffer::Iterator it = buf->begin(); it != buf->end(); ++it) {
        if (it == buf->current()) continue;
        nav = it->get();
        if (!nav) {
            LogError << "EvtNavigator is nullptr\n";
            res.ok = false;
            return res;
        }
        m_other_ts = TimeStamp{nav->TimeStamp().GetTimeSpec()};
        m_other_type = getDetectorType(nav);
        if (m_other_type == DetectorType::UNKNOWN) {
            LogInfo << "Unexpected entry type (" << nav->getDetectorType() << ") at " << m_other_ts << ". Ignoring\n";
            continue;
        }
        LogDebug << "Current entry: (type: " << static_cast<int>(m_cur_type) << ", ts: " << m_cur_ts << ")\n";
        LogDebug << "Other entry: (type: " << static_cast<int>(m_other_type) << ", ts: " << m_other_ts << ")\n";
        if ( (m_cur_type & m_other_type) != DetectorType::UNKNOWN ) continue; // current event has already assotiated an event with same type
        TimeStamp diff_ts = m_cur_ts - m_other_ts;
        double diff_ts_ns = static_cast<double>(diff_ts.GetSec()) * 1.0e9 + static_cast<double>(diff_ts.GetNanoSec());
        if (diff_ts_ns < m_time_window.first || m_time_window.second < diff_ts_ns) continue;
        LogInfo << "Entries are associated: " << m_cur_ts << " - " << m_other_ts << " = " << diff_ts_ns << " ns\n";

        LoadingResult other_res = loadNav(nav);
        res.ok &= other_res.ok;
        res.cd_count += other_res.cd_count;
        res.wp_count += other_res.wp_count;
        res.tt_count += other_res.tt_count;
        if (!res.ok) return res;

        changeRefTime(diff_ts_ns);
        m_cur_type |= m_other_type;
    }

    return res;
}

DetectorType JointLoader::getDetectorType(JM::EvtNavigator* nav) {
    DetectorType type = DetectorType::UNKNOWN;

    JM::EvtNavigator::DetectorType evt_type = nav->getDetectorType();

    if (evt_type == JM::EvtNavigator::DetectorType::CD) type |= DetectorType::CD;
    if (evt_type == JM::EvtNavigator::DetectorType::WP) type |= DetectorType::WP;
    if (evt_type == JM::EvtNavigator::DetectorType::TT) type |= DetectorType::TT;

    return type;
}

void JointLoader::changeRefTime(double diff_ts) {
    if ( (m_other_type & DetectorType::CD) == DetectorType::CD ) changeRefTimeInRange(diff_ts, m_cd_it, m_wp_it);
    if ( (m_other_type & DetectorType::WP) == DetectorType::WP ) changeRefTimeInRange(diff_ts, m_wp_it, m_tt_it);
    if ( (m_other_type & DetectorType::TT) == DetectorType::TT ) changeRefTimeInRange(diff_ts, m_tt_it, m_pmt_table->end());
}

void JointLoader::changeRefTimeInRange(double diff_ts, PmtTable::iterator first, PmtTable::iterator last) {
    float diff_ts_f32 = static_cast<float>(diff_ts);
    for (PmtTable::iterator it = first; it != last; ++it) {
        if (!it->used) continue;
        it->fht -= diff_ts;
        for (float& time : it->hittime) {
            time -= diff_ts_f32;
        }
    }
}

void JointLoader::unloadPrev() {
    if ( (m_cur_type & DetectorType::CD) == DetectorType::CD ) unloadRange(m_cd_it, m_wp_it);
    if ( (m_cur_type & DetectorType::WP) == DetectorType::WP ) unloadRange(m_wp_it, m_tt_it);
    if ( (m_cur_type & DetectorType::TT) == DetectorType::TT ) unloadRange(m_tt_it, m_pmt_table->end());
}

void JointLoader::unloadRange(PmtTable::iterator first, PmtTable::iterator last) {
    for (PmtTable::iterator it = first; it != last; ++it) {
        it->used = false;
    }
}