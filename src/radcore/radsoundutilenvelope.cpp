// UNIT-NOTE: radcore/radsoundutilenvelope.cpp: .text 0x801ED42C-0x801ED864, .data 0x80267250-0x80267358.
#include "radcore/radsoundutil.h"

struct radSoundUtilEnvelopePoint {
    float x; // 0x0
    float y; // 0x4
};

class radSoundUtilEnvelope : public IRadSoundUtilEnvelope, public radRefCount {
public:
    radSoundUtilEnvelope();
    virtual ~radSoundUtilEnvelope();

    virtual void AddRef();
    virtual void Release();
    virtual void AddPoint(float x, float y);
    virtual void RemovePoint(float x);
    virtual void Clear();
    virtual float GetValue(float x);

    radSoundUtilEnvelopePoint* m_pPoints; // 0x10 (sorted by x)
    unsigned int m_numPoints;             // 0x14
};

// 0x801ED42C
radSoundUtilEnvelope::radSoundUtilEnvelope() : radRefCount(0), m_pPoints(0), m_numPoints(0) {
}

// 0x801ED48C
radSoundUtilEnvelope::~radSoundUtilEnvelope() {
    Clear();
}

// 0x801ED52C
// NONMATCHING: scheduling only (the two argument fmr moves are placed earlier)
void radSoundUtilEnvelope::AddPoint(float x, float y) {
    m_numPoints++;
    radSoundUtilEnvelopePoint* pPoints = (radSoundUtilEnvelopePoint*)fn_801D1564(
        m_thisAllocator, m_numPoints * sizeof(radSoundUtilEnvelopePoint));
    unsigned int j = 0;
    for (unsigned int i = 0; i < m_numPoints; i++) {
        if (j < m_numPoints - 1) {
            if (m_pPoints[j].x < x) {
                pPoints[i] = m_pPoints[j];
                j++;
            } else {
                pPoints[i].x = x;
                pPoints[i].y = y;
            }
        } else {
            pPoints[i].x = x;
            pPoints[i].y = y;
        }
    }
    if (m_pPoints != 0) {
        fn_801D1508(m_thisAllocator, m_pPoints);
    }
    m_pPoints = pPoints;
}

// 0x801ED628
void radSoundUtilEnvelope::RemovePoint(float x) {
    if (m_numPoints != 0) {
        m_numPoints--;
        radSoundUtilEnvelopePoint* pPoints = (radSoundUtilEnvelopePoint*)fn_801D1564(
            m_thisAllocator, m_numPoints * sizeof(radSoundUtilEnvelopePoint));
        // (sic) i never advances: the original loops forever unless every point matches x
        unsigned int i = 0;
        unsigned int j = 0;
        while (i < m_numPoints) {
            if (x == m_pPoints[j].x) {
                j++;
            } else {
                pPoints[i] = m_pPoints[j];
            }
        }
        fn_801D1508(m_thisAllocator, m_pPoints);
        m_pPoints = pPoints;
    }
}

// 0x801ED6D4
void radSoundUtilEnvelope::Clear() {
    if (m_pPoints != 0) {
        fn_801D1508(m_thisAllocator, m_pPoints);
        m_numPoints = 0;
        m_pPoints = 0;
    }
}

// 0x801ED71C
float radSoundUtilEnvelope::GetValue(float x) {
    if (m_numPoints != 0) {
        radSoundUtilEnvelopePoint* pHigh = m_pPoints + m_numPoints - 1;
        radSoundUtilEnvelopePoint* pLow = m_pPoints;
        radSoundUtilEnvelopePoint* pForward = pLow;
        radSoundUtilEnvelopePoint* pBackward = pHigh;
        for (unsigned int i = 0; i < m_numPoints; i++) {
            if (pForward->x <= x) {
                pLow = pForward;
            }
            if (pBackward->x > x) {
                pHigh = pBackward;
            }
            pForward++;
            pBackward--;
        }
        if (pHigh->x != pLow->x) {
            float t = (x - pLow->x) / (pHigh->x - pLow->x);
            float offset = t * (pHigh->y - pLow->y);
            return pLow->y + offset;
        }
        return pLow->y;
    }
    return 0.0f;
}

// 0x801ED7BC
IRadSoundUtilEnvelope* radSoundUtilEnvelopeCreate(radMemoryAllocator allocator) {
    return new (allocator) radSoundUtilEnvelope();
}

// 0x801ED7F0
void radSoundUtilEnvelope::AddRef() {
    radRefCount::AddRef();
}

// 0x801ED800
void radSoundUtilEnvelope::Release() {
    radRefCount::Release();
}

// @rename 0x801ED85C @4@__dt__20radSoundUtilEnvelopeFv
