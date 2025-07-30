#include "utils/LoadHelper.hpp"

#include "SniperKernel/SniperLog.h"

#include "Identifier/CdID.h"
#include "Identifier/Identifier.h"
#include "Identifier/JunoDetectorID.h"
#include "Identifier/TtID.h"
#include "Identifier/WpID.h"

bool details::loadCol(CalibPmtList::const_iterator clb_first, CalibPmtList::const_iterator clb_last, PmtTable::iterator table_first, PmtTable::iterator table_last) {
    for (CalibPmtList::const_iterator it = clb_first; it != clb_last; ++it) {
        Identifier id = Identifier((*it)->pmtId());
        int i;

        if (!(*it)->charge().size() || !(*it)->time().size()) {
            LogWarn << "PMT (id: " << id.getValue() 
                    << ") is used (in the CalibPmtChannel list) but has no T/Q pairs (size = (" 
                    << (*it)->charge().size() << ", "
                    << (*it)->time().size() << "!\n";
        }
        
        if (JunoDetectorID::isCd(id)) {
            i = CdID::module(id);
        }
        else if (JunoDetectorID::isWp(id)) {
            i = WpID::module(id);
        }
        else {
            LogError << "PMT of ID: " << id << " is not a CD nor WP PMT." << std::endl;
            return false;
        }

        if (i < 0 || std::distance(table_first, table_last) <= i) {
            LogError << "PMT of ID: " << id << " is out of range. Index is " << i << ", while the range is " << std::distance(table_first, table_last) << "." << std::endl;
            return false;
        }

        PmtTable::iterator it_table = table_first + i;
        it_table->value = (*it)->pmtId();
        it_table->used = true;
        it_table->q = (*it)->nPE();
        if (JunoDetectorID::isCd(id)) {
            it_table->fht = (*it)->firstHitTime();
        }
        else if (JunoDetectorID::isWp(id)) {
            it_table->fht = *std::min_element((*it)->time().begin(), (*it)->time().end()); // should be firstHitTime() but fht is offset by 100 in the software
        }
        it_table->hitq = (*it)->charge();
        it_table->hittime = (*it)->time();
    }
    return true;
}

bool details::loadCdGeom(PmtTable::iterator first, PmtTable::iterator last, CdGeom* geom, double res_20inch, double res_3inch) {
    for (PmtTable::iterator it = first; it != last; ++it) {
        Identifier id = Identifier(CdID::id(CdID::offset_cd_spmt(std::distance(first, it)), 0));
        PmtGeom* pmt = geom->getPmt(id);
        if (!pmt) {
            LogError << "Failed to get PMT for CD of ID: " << id << '\n';
            return false;
        }
        it->pmtid = id.getValue();
        it->used = false;
        it->pos = pmt->getCenter();
        it->loc = 1;
        if (CdID::is20inch(id)) {
            it->res = res_20inch;
            int id_module = CdID::module(id);
            it->type = Pmttype::_PMTINCH20;
        } 
        else if (CdID::is3inch(id)) {
            it->res = res_3inch;
            it->type = Pmttype::_PMTINCH3;
        }
        else {
            LogError << "PMT ID: " << id << " is not a 20-inch nor a 3-inch PMT\n";
            return false;
        }
    }
    return true;
}