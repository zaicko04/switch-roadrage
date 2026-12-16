#ifndef SCROOBY_RVECTOR_H
#define SCROOBY_RVECTOR_H

// rVector<T>: Scrooby's growable array (vtable { dtor }), size 0x14. Instantiated in the XML TU
// (game/XMLNode.cpp: rVector<XMLNode *> 0x8011E240, rVector<XMLAttribute *> 0x8011E2A8) and in
// FeResourceManager (one rVector per resource kind).
//
// The two TUs that instantiate it need two shapes (one template, knob SCROOBY_RVECTOR_XML_FORM,
// defined by scrooby/XMLNode.h before including this header):
// - FeResourceManager inlines GetSize/operator[] (operator[] returns a reference) and copies in
//   Resize through the extra Copy() level;
// - the XML TU calls GetSize/operator[] out of line (operator[] returns the element by value,
//   0x8011E094 / 0x8011E19C, defined in src/game/XMLNode.cpp) and assigns directly in Resize
//   (Copy() costs Insert an 8-byte frame slot there).

template <class T>
class rVector {
public:
    rVector() : m_data(0), m_size(0), m_capacity(0), m_grow(10) {}
    virtual ~rVector() { Clear(); }

    void Clear() {
        delete[] m_data;
        m_data = 0;
        m_size = 0;
        m_capacity = 0;
    }
    void Insert(const T& item, int index);
    // The extra inline level keeps FeResourceManager's entry operator= out of line (0x801182CC).
    static void Copy(T& dst, const T& src) { dst = src; }
    void Resize(int capacity) {
        T* data = new T[capacity];
        if (m_size > capacity) {
            m_size = capacity;
        }
        for (int i = 0; i < m_size; i++) {
#ifdef SCROOBY_RVECTOR_XML_FORM
            data[i] = m_data[i];
#else
            Copy(data[i], m_data[i]);
#endif
        }
        delete[] m_data;
        m_data = data;
        m_capacity = capacity;
    }
#ifdef SCROOBY_RVECTOR_XML_FORM
    int GetSize();
    T operator[](int index);
#else
    int GetSize() { return m_size; }
    T& operator[](int i) { return m_data[i]; }
#endif
    // Load state of entry i (0 when out of range); FeResourceManager entries only.
    int GetState(int i) {
        if (i >= m_size) {
            return 0;
        }
        return m_data[i].GetState();
    }

    T* m_data;      // 0x4
    int m_size;     // 0x8
    int m_capacity; // 0xC
    int m_grow;     // 0x10
};

template <class T>
void rVector<T>::Insert(const T& item, int index) {
    if (m_size + 1 > m_capacity) {
        Resize(m_size + m_grow);
    }
    for (int i = m_size; i > index; i--) {
        m_data[i + 1] = m_data[i];
    }
    m_data[index] = item;
    m_size++;
}

#endif
