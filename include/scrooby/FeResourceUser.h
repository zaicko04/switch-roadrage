#ifndef SCROOBY_FERESOURCEUSER_H
#define SCROOBY_FERESOURCEUSER_H

// FeResourceUser: the resources a page declares (Images, TextBibles, TextStyles, MovieClips,
// Pure3dFiles), each kept as a table of FeResourceEntry (name -> resource-manager handle).
// Non-virtual base of FePage at 0x9C.
// TU .text 0x801112DC-0x80111A38 (inside the provisional unit scrooby/FeScreen.cpp; the source is
// src/scrooby/FeResourceUser.cpp), .data 0x802492D0-0x80249358 (vtable 0x8024934C: { dtor }).

#include "scrooby/FeParent.h"

class FeResourceUser {
public:
    FeResourceUser();          // 0x801112DC
    virtual ~FeResourceUser(); // 0x80111304

    void AddImage(const char* name, const char* filename);     // 0x801113A4
    void AddTextBible(const char* name, const char* filename); // 0x80111468
    void AddTextStyle(const char* name, const char* filename); // 0x8011152C
    void AddMovieClip(const char* name, const char* filename); // 0x801115F0
    void AddPure3dFile(const char* name, const char* filename, const char* inventory,
                       const char* animation, const char* camera); // 0x801116B4

    int GetImage(const char* name);      // 0x801117F4
    int GetTextStyle(const char* name);  // 0x80111868
    int GetTextBible(const char* name);  // 0x801118DC
    int GetMovieClip(const char* name);  // 0x80111950
    int GetPure3dFile(const char* name); // 0x801119C4

    tLinearTable* m_images;      // 0x4
    tLinearTable* m_textStyles;  // 0x8
    tLinearTable* m_textBibles;  // 0xC
    tLinearTable* m_movieClips;  // 0x10
    tLinearTable* m_pure3dFiles; // 0x14
};

#endif
