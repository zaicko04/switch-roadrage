#ifndef SR_CARRAY_H
#define SR_CARRAY_H

// Growable array template (RTTI name "sr::CArray<T>"). Every member is inline, so each TU that
// uses an instantiation emits its own weak copies of the destructor and Insert(). The
// instantiations for bool, char*, Scrooby::Drawable* and Scrooby::Text* are emitted in the
// CGuiMenu TU (0x80022458-0x80022C68).
// size 0x10
namespace sr {

template <class T>
class CArray {
public:
    CArray() : m_data(0), m_count(0), m_capacity(0) {}
    virtual ~CArray() { delete[] m_data; }

    // Inserts item at index (callers append: index == m_count). Grows by exactly one slot.
    // Note: the shift loop starts one element past the end (as in the original).
    void Resize(int size) {
        T* newData = new T[size];
        if (m_count > size) {
            m_count = size;
        }
        for (int i = 0; i < m_count; i++) {
            newData[i] = m_data[i];
        }
        delete[] m_data;
        m_data = newData;
        m_capacity = size;
    }
    void Insert(const T& item, int index) {
        if (m_count + 1 > m_capacity) {
            Resize(m_count + 1);
        }
        for (int i = m_count; i > index; i--) {
            m_data[i + 1] = m_data[i];
        }
        m_data[index] = item;
        m_count++;
    }

    void Add(const T& item) { Insert(item, m_count); }
    void Clear() {
        for (int i = 0; i < m_capacity; i++) {
            m_data[i] = 0;
        }
        m_count = 0;
    }
    // Deletes the elements (pointer instantiations only) and empties the array.
    void DeleteAll() {
        for (int i = 0; i < m_capacity; i++) {
            if (i < m_count) {
                delete m_data[i];
            }
            m_data[i] = 0;
        }
        m_count = 0;
    }
    T& operator[](int i) { return m_data[i]; }
    T Get(int i) const { return m_data[i]; }
    int Count() const { return m_count; }

    T* m_data;      // 0x4
    int m_count;    // 0x8
    int m_capacity; // 0xC
};

} // namespace sr

#endif
