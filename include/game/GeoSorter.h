#ifndef GAME_GEOSORTER_H
#define GAME_GEOSORTER_H

#include "msl/list"

// A list of geometry to sort before drawing. Only the ctor and dtor are known so far.
// vtable 0x8020C794. size 0xC
class GeoSorter {
public:
    GeoSorter();
    virtual ~GeoSorter();

    // Not a pointer list: pointer lists share msl/list's __list_imp<const void*> instances (the
    // ctor at 0x80039838), while this TU has its own weak list ctor/clear.
    std::list<unsigned int> m_list; // 0x4
};

#endif
