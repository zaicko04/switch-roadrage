#ifndef RADCORE_RADLINKEDCLASS_H
#define RADCORE_RADLINKEDCLASS_H

// radcore radLinkedClass<T>: an intrusive doubly linked list of every live T (newest first). T
// derives from it; the links point at the T objects, not at the radLinkedClass subobjects.
template <class T>
class radLinkedClass {
public:
    radLinkedClass() {
        m_pLinkedClassNext = s_pLinkedClassHead;
        if (m_pLinkedClassNext != 0) {
            m_pLinkedClassNext->m_pLinkedClassPrevious = static_cast<T*>(this);
        }
        m_pLinkedClassPrevious = 0;
        s_pLinkedClassHead = static_cast<T*>(this);
    }
    ~radLinkedClass() {
        if (m_pLinkedClassPrevious != 0) {
            m_pLinkedClassPrevious->m_pLinkedClassNext = m_pLinkedClassNext;
        } else {
            s_pLinkedClassHead = m_pLinkedClassNext;
        }
        if (m_pLinkedClassNext != 0) {
            m_pLinkedClassNext->m_pLinkedClassPrevious = m_pLinkedClassPrevious;
        }
    }

    static T* GetLinkedClassHead() { return s_pLinkedClassHead; }
    T* GetLinkedClassNext() { return m_pLinkedClassNext; }

    static T* s_pLinkedClassHead; // defined by each T's TU
    T* m_pLinkedClassNext;        // 0x0
    T* m_pLinkedClassPrevious;    // 0x4
};

#endif
