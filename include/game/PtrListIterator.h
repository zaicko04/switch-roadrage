#ifndef GAME_PTRLISTITERATOR_H
#define GAME_PTRLISTITERATOR_H

// The game's std::list<T*> instances (Behaviour*, cGrid*, TriggerVolume*, NavNode*, ...) all
// call one set of weak pointer-list functions, named after the first user,
// std::list<Scrooby::Drawable*> (CGuiScreenCredits TU: ctor 0x80039838, insert 0x8003976C,
// clear 0x800396F4). Their element type is therefore spelled Scrooby::Drawable* everywhere.
//
// In loops over those lists the original builds begin()/end() iterators through the
// out-of-line iterator(node*) constructor 0x800396EC (weak, CGuiScreenCredits TU: really
// std::__list_imp<const void*>::iterator::iterator(node_base*)), which msl/list inlines.
// PtrListIterator models that iterator with the constructor declared out of line; it is the one
// shared definition (formerly AiPtrIterator, cGridPtrIterator, DriverListIterator and
// LocatorPtrIterator). NavSolver.h derives its iterator from the real msl one instead.
#include "msl/list"

namespace Scrooby {
class Drawable;
}

typedef std::list<Scrooby::Drawable*> PtrList;

struct PtrListIterator {
    PtrListIterator() {}
#ifdef PORT
    // (the weak out-of-line copy is never emitted in the port's units)
    PtrListIterator(std::__list_node_base* node) : node_(node) {}
#else
    PtrListIterator(std::__list_node_base* node); // 0x800396EC
#endif
    Scrooby::Drawable*& operator*() const { return ((PtrList::node*)node_)->value_; }
    bool operator!=(const PtrListIterator& x) const { return node_ != x.node_; }
    bool operator==(const PtrListIterator& x) const { return node_ == x.node_; }
    PtrListIterator& operator++() {
        node_ = node_->next_;
        return *this;
    }

    std::__list_node_base* node_; // 0x0
};

// The element stored in a list node.
inline Scrooby::Drawable*& PtrListValue(std::__list_node_base* node) {
    return ((PtrList::node*)node)->value_;
}

#endif
