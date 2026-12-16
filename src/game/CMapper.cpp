#include "game/CMapper.h"
#include "game/CMappable.h"

// 0x80006FA8
CMapper::~CMapper() {}

// 0x80006FFC
int CMapper::fn_80006FFC(int unk) {
    m_unk8 = unk;
    return 0;
}

// 0x80007008
int CMapper::SetTarget(CMappable* target) {
    m_target = target;
    return 0;
}

// 0x80007014
int CMapper::AddMapping(int from, int to) {
    if (m_count >= 50) {
        return 1;
    }
    m_map[m_count].from = from;
    m_map[m_count].to = to;
    m_count++;
    return 0;
}

// 0x80007058
int CMapper::fn_80007058(int from) {
    for (int i = 0; i < m_count; i++) {
        if (m_target && m_map[i].from == from) {
            return m_map[i].to;
        }
    }
    return -1;
}

// 0x800070AC
int CMapper::fn_800070AC(int to) {
    for (int i = 0; i < m_count; i++) {
        if (m_target && m_map[i].to == to) {
            return m_map[i].from;
        }
    }
    return -1;
}

// 0x80007100
int CMapper::OnButton(int controllerId, int buttonId, float value) {
    for (int i = 0; i < m_count; i++) {
        if (m_target && m_map[i].from == buttonId) {
            m_target->OnButton(controllerId, m_map[i].to, value);
        }
    }
    return 0;
}

// 0x80007194
void CMapper::fn_80007194() {
    m_target->fn_80006E88();
}

// 0x800071C4
void CMapper::fn_800071C4() {
    m_target->fn_80006E8C();
}

// @rename 0x800071F4 Reset__7CMapperFv
// @rename 0x80007204 @4@OnButton__7CMapperFiif
