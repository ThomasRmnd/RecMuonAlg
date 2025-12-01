#ifndef RECMUONALG_UTILS_TTGEOMHELPER_HPP_
#define RECMUONALG_UTILS_TTGEOMHELPER_HPP_

#include <unordered_map>
#include <string>
#include <vector>

#include <TVector3.h>

#include "Identifier/Identifier.h"

class TTGeomHelper {

public:

    typedef std::pair<unsigned int, TVector3> value_type;

    typedef std::vector<value_type>                          vector_type;
    typedef std::unordered_map<unsigned int, std::ptrdiff_t> map_type;

    typedef vector_type::size_type       size_type;
    typedef vector_type::difference_type difference_type;
    typedef vector_type::const_reference const_reference;
    typedef vector_type::const_iterator  const_iterator;


    TTGeomHelper(const std::string& filepath);

    ~TTGeomHelper() = default;

    bool fill();
    void clear_position() { vector_type().swap(m_pos); } // Ensure deallocation

    size_type size() const { return m_pos.size(); }

    std::ptrdiff_t index(const Identifier& id) const;
    const TVector3& position(const Identifier& id) const;

    const_iterator begin() const { return m_pos.begin(); }
    const_iterator cbegin() const { return m_pos.cbegin(); }
    const_iterator end() const { return m_pos.end(); }
    const_iterator cend() const { return m_pos.cend(); }

private:

    std::string m_filename;
    vector_type m_pos;
    map_type m_id2idx;

};

#endif // RECMUONALG_UTILS_TTGEOMHELPER_HPP_