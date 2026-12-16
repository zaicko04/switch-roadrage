// UNIT-NOTE: game/Scenegraph_Drawable.cpp, pure3d/tSafeEntityCaster_ParticleSystemOnGeom2D_.cpp and
// game/unk_8013E758.cpp form one TU: .text 0x8013E678-0x8013E794 (.data most likely
// 0x8024D75C-0x8024D948, the tSafeEntityCaster<...> names/vtables and the ParticleSystemOnGeom2D,
// PhComposite and FlexJointDef RTTI). It is not the tail of PhSTreeObj (that TU ends with its own
// __sinit at 0x8013E63C). Every non-weak function of this TU was dead-stripped by the linker;
// what remains is the weak inlines its vtables needed and the TU's __sinit (the usual header
// statics):
//   0x8013E678 an inline tDrawablePose-family getter (vtable slot 14 of tCompoundMesh,
//              tCompositeDrawable, tDrawablePose, tPolySkin; returns the word at 0x14)
//   0x8013E680 an inline Scenegraph::Drawable getter (vtable slot 16; returns the word at 0x1C)
//   0x8013E688 tSafeEntityCaster<ParticleSystemOnGeom2D>::Cast
//   0x8013E6BC tSafeEntityCaster<PhComposite>::Cast
//   0x8013E6F0 tSafeEntityCaster<FlexJointDef>::Cast
//   0x8013E724 tSafeEntityCaster<tPolySkin>::Cast
//   0x8013E758 __sinit
// The stripped code is replaced by a stand-in (@stripped) that only makes CW emit the weak copies.
#include "radmath/vector.hpp"

#include "pure3d/tEntityStore.h"
#include "pure3d/tDrawablePose.h"
#include "pure3d/tPolySkin.h"
#include "pure3d/scenegraph.h"

// TODO(header): game entity types (only their RTTI is needed here)
class ParticleSystemOnGeom2D : public tEntity {};
class PhComposite : public tEntity {};
class FlexJointDef : public tEntity {};
// end TODO(header)

// TODO(header): unknown 8-byte type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;   // 0x0
    int m_unk4; // 0x4
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

// Stand-in for the stripped code that instantiated the weak inlines (see UNIT-NOTE).
// @stripped
void Scenegraph_Drawable_EmitWeakInlines(tDrawablePose* pose, Scenegraph::Drawable* drawable) {
    pose->GetSkeleton();
    drawable->GetDrawable();
    // CW emits these weak copies in reverse order of instantiation
    tSafeEntityCaster<tPolySkin> c3;
    c3.Cast(0);
    tSafeEntityCaster<FlexJointDef> c2;
    c2.Cast(0);
    tSafeEntityCaster<PhComposite> c1;
    c1.Cast(0);
    tSafeEntityCaster<ParticleSystemOnGeom2D> c0;
    c0.Cast(0);
}

// @rename 0x8013E678 GetSkeleton__13tDrawablePoseFv
// @rename 0x8013E680 GetDrawable__Q210Scenegraph8DrawableFv
// @rename 0x8013E688 Cast__43tSafeEntityCaster<22ParticleSystemOnGeom2D>FP7tEntity
// @rename 0x8013E6BC Cast__32tSafeEntityCaster<11PhComposite>FP7tEntity
// @rename 0x8013E6F0 Cast__33tSafeEntityCaster<12FlexJointDef>FP7tEntity
// @rename 0x8013E724 Cast__29tSafeEntityCaster<9tPolySkin>FP7tEntity
// @rename 0x8013E758 __sinit_Scenegraph_Drawable_cpp

// (merged from pure3d/tSafeEntityCaster_ParticleSystemOnGeom2D_.cpp)
// @rename 0x8013E688 Cast__43tSafeEntityCaster<22ParticleSystemOnGeom2D>FP7tEntity
// @rename 0x8013E6BC Cast__32tSafeEntityCaster<11PhComposite>FP7tEntity
// @rename 0x8013E6F0 Cast__33tSafeEntityCaster<12FlexJointDef>FP7tEntity
// @rename 0x8013E724 Cast__29tSafeEntityCaster<9tPolySkin>FP7tEntity
// (merged from game/unk_8013E758.cpp)
// @rename 0x8013E758 __sinit_Scenegraph_Drawable_cpp
