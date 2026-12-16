// UNIT-NOTE: the CNameEntry TU is .text 0x8004B278-0x8004B7F8 (.data 0x8020B0F8-0x8020B168,
// .rodata 0x801FCC38-0x801FCC53). Its __sinit (0x8004B7BC, the usual header statics) is the
// finished unit game/unk_8004B7BC.cpp, which is kept separate for now; when merged, the statics
// of that file go at the end of this one.
#include "game/CNameEntry.h"

// TODO(header): MSL C library
extern "C" char* strcpy(char* dst, const char* src);
extern "C" unsigned long strlen(const char* s);
// end TODO(header)

// @data 0x801FCC38 s_letters
static const char s_letters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";

// @data 0x8020B0F8 s_keyPos
// Screen offsets of the keys: 26 letters, then "delete" and "end".
static CNameEntryPos s_keyPos[28] = {
    {0x00, 0x00}, {0x16, 0x00}, {0x2C, 0x00}, {0x42, 0x00}, {0x58, 0x00}, {0x6E, 0x00},
    {0x84, 0x00}, {0x9A, 0x00}, {0xAD, 0x00}, {0xBF, 0x00}, {0xD4, 0x00},
    {-0x02, -0x22}, {0x13, -0x22}, {0x29, -0x22}, {0x3F, -0x22}, {0x55, -0x22}, {0x6B, -0x22},
    {0x80, -0x22}, {0x95, -0x22}, {0xAB, -0x22}, {0xBF, -0x22}, {0xD4, -0x22},
    {0x47, -0x47}, {0x5F, -0x47}, {0x74, -0x47}, {0x89, -0x47},
};

// 0x8004B278
CNameEntry::CNameEntry() {
    m_row = 0;
    m_col = 0;
    m_name = new char[0x101];
    for (int i = 0; i <= 0x100; i++) {
        m_name[i] = 0;
    }
    m_length = 0;
    m_maxLen = 0x100;
}

// 0x8004B3C0
CNameEntry::~CNameEntry() {
    delete[] m_name;
}

// 0x8004B414
void CNameEntry::MoveLeft() {
    if (m_row == 3) {
        if (m_col == 1) {
            m_col += 4;
        } else {
            m_col += 3;
        }
        m_row = 0;
        return;
    }
    if (m_row == 1) {
        m_col -= 3;
        if (m_col < 0) {
            m_col = 0;
        }
        if (m_col >= 4) {
            m_col = 3;
        }
    }
    if (m_row == 2 && m_col > 1) {
        m_col = 1;
    }
    m_row++;
}

// 0x8004B4B8
void CNameEntry::MoveUp() {
    if (m_row == 0) {
        m_col -= 3;
        if (m_col < 0) {
            m_col = 0;
        }
        if (m_col >= 2) {
            m_col = 1;
        }
        m_row = 3;
        return;
    }
    if (m_row == 2) {
        m_col += 3;
    }
    if (m_row == 3 && m_col == 1) {
        m_col++;
    }
    m_row--;
}

// 0x8004B548
void CNameEntry::MoveDown() {
    m_col++;
    if (m_row >= 3) {
        if (m_col >= 2) {
            m_col = 0;
            m_row = 0;
        }
        return;
    }
    if (m_row == 2 && m_col > 3) {
        m_col = 0;
        m_row++;
    }
    if (m_col >= 11) {
        m_col %= 11;
        m_row++;
    }
}

// 0x8004B5D8
void CNameEntry::MoveRight() {
    if (m_row == 0) {
        if (m_col == 0) {
            m_col = 1;
            m_row = 3;
            return;
        }
        m_col--;
        return;
    }
    if (m_row == 3 && m_col == 0) {
        m_col = 3;
        m_row = 2;
        return;
    }
    if (m_col == 0) {
        m_col = 10;
        m_row--;
        return;
    }
    m_col--;
}

// 0x8004B668
int CNameEntry::GetCursorPos() {
    short key;
    if (m_row == 3) {
        if (m_col == 0) {
            key = 26;
        } else {
            key = 27;
        }
    } else {
        key = m_row * 11 + m_col;
    }
    return *(int*)&s_keyPos[key];
}

// 0x8004B6B8
bool CNameEntry::Select() {
    if (m_row == 3) {
        if (m_col == 0 && m_length > 0) {
            m_length--;
            m_name[m_length] = 0;
        }
    } else {
        if (m_length < m_maxLen) {
            int idx = m_row * 11 + m_col;
            m_name[m_length] = s_letters[idx];
            m_length++;
            m_name[m_length] = 0;
        }
        if (m_length == m_maxLen) {
            m_col = 1;
            m_row = 3;
        }
    }
    return true;
}

// 0x8004B770
void CNameEntry::SetName(const char* name) {
    strcpy(m_name, name);
    m_length = strlen(name);
}
