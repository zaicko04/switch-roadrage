// The PhizAICollSolver TU: .text 0x8008F350-0x80090D0C, .data 0x80213148-0x802131CF.
#define RMT_VECTOR_COPY_CTOR
#define RMT_VECTOR_ASSIGN
#include "game/PhizAICollSolver.h"
#include "game/PhizSim.h"

#include "game/PhCollData.h"
#include "game/PhContact.h"
#include "game/PhOBBox.h"
#include "game/PhParticle.h"
#include "game/PhSymMat.h"
#include "game/iPhBasicObjParam.h"

// @rename 0x8013FC70 __ct__13VoidPListLockFP15PhCollisionList
// @rename 0x8013FC84 __dt__13VoidPListLockFv

// TODO(header): PhVector (the physics library's vectors are rmt::Vector; local alias)
typedef rmt::Vector PhVector;
// end TODO(header)

// TODO(header): the game's car physics object (PhBasicObj::m_unk10 of a car's body)
struct PhizCar {
    unsigned char m_pad0[0x4];
    bool m_touched;          // 0x4
    unsigned char m_pad5[0x3];
    PhizCar* m_owner;        // 0x8
    unsigned char m_padC[0x1C];
    PhVector m_pos;          // 0x28
    unsigned char m_pad34[0x50];
    float m_height;          // 0x84
    unsigned char m_pad88[0xA0];
    PhParticle* m_dyn;       // 0x128
    unsigned char m_pad12C[0x1AD];
    bool m_pushed;           // 0x2D9
    unsigned char m_pad2DA[0x78];
    bool m_wallScrape;       // 0x352
    bool m_wallGlance;       // 0x353
    bool m_breakableHit;     // 0x354
    unsigned char m_pad355[0x3];
    PhVector m_push;         // 0x358
    float m_scrapeScale;     // 0x364
    float m_glanceScale;     // 0x368
    float m_breakableScale;  // 0x36C
};
extern "C" void fn_800B29B4(PhizCar* car, PhVector* out); // car position
#ifdef PORT
// Wheel::AddContact(const Vector*, float, float, float, const Vector*, const Vector*, int): the
// real parameter order (the GameCube passes the floats in f1..f3 wherever they are declared).
extern "C" void fn_800B54AC(PhizCar* car, PhVector* normal, float depth, float margin0, float margin1,
                            PhVector* point0, PhVector* point1, int type); // hit a static
#else
extern "C" void fn_800B54AC(PhizCar* car, PhVector* normal, PhVector* point0, PhVector* point1,
                            int type, float depth, float margin0, float margin1); // hit a static
#endif
// end TODO(header)

inline float Dot(const PhVector& a, const PhVector& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline float PhAbs(float f) {
    int bits = *(int*)&f & 0x7FFFFFFF;
    return *(float*)&bits;
}

inline PhVector ToPh(const rmt::Vector& v) {
    return PhVector(v.x, v.y, v.z);
}

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): unknown 8-byte type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;     // 0x0
    int m_unk4;   // 0x4
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

int PhizAICollSolver::s_maxPasses = 3;

// @rename 0x8012BA5C __ct__12PhCollSolverFv
// @rename 0x8012BAA4 __dt__12PhCollSolverFv

// 0x8008F350
// NONMATCHING: the target's frame is 8 bytes larger (0x20 vs 0x18), as in DialogManager's ctor
PhizAICollSolver::PhizAICollSolver() {
    m_sim = 0;
    m_staticHit = 0;
    m_unk68 = 0;
    m_unk6C = 0;
    m_unk70 = 0;
    m_unk74 = 0;
    m_unk78 = 0;
    m_unk7C = 0;
    m_unk80 = 0;
}

// 0x8008F3B4
PhizAICollSolver::~PhizAICollSolver() {}

// 0x8008F418
void PhizAICollSolver::Solve(iPhEnv* env, PhCollisionList* list) {
    VoidPListLock lock(list);
    char unused[0x20]; // frame filler (the original reserves this space; source unknown)
    if (list->m_count == 0) {
        return;
    }
    int count;
    int i;
    int pass;
    m_env = env;
    m_list = list;
    pass = 0;
    count = m_list->GetCount();
    m_unk80 = 0;
    m_firstPass = true;
    do {
        m_done = true;
        for (i = 0; i < count; i++) {
            PhContact** p = (PhContact**)&m_list->m_data[i];
            if ((*p)->m_active) {
                m_contact = *p;
                SolveContact();
            }
        }
        m_firstPass = false;
        pass++;
    } while (!m_done && pass < s_maxPasses);
}

// 0x8008F51C
// NONMATCHING: ~95%. The target frame is 0x830 vs 0x408 here (the original evidently builds
// many more stack temporaries, likely PhVector operator results), so every stack offset and
// most register numbers differ; also the body mass loads for fn_800B54AC are scheduled body1
// first, and the box-extent index uses lfsx where we emit add+lfs.
void PhizAICollSolver::SolveContact() {
    PhContact saved = *m_contact;
    bool keep = true;
    if (!m_contact->m_valid) {
        return;
    }

    PhCollEl* obj0 = m_contact->m_el0;
    PhCollEl* obj1 = m_contact->m_el1;
    bool static0 = false;
    bool static1 = false;
    if (obj0->m_unk3C == 1) {
        static0 = true;
    }
    if (obj1->m_unk3C == 1) {
        static1 = true;
    }
    if (obj0->m_unk3C == 6) {
        PhBasicObj* user = obj0->m_owner;
        if (user->GetType() & 2) {
            user->SetType(0xC);
        }
    }
    if (obj1->m_unk3C == 6) {
        PhBasicObj* user = obj1->m_owner;
        if (user->GetType() & 2) {
            user->SetType(0xC);
        }
    }

    if ((obj0->m_unk3C == 2 && obj1->m_unk3C == 4) || (obj1->m_unk3C == 2 && obj0->m_unk3C == 4)) {
        PhVector point0 = m_contact->GetPoint0();
        PhVector point1 = m_contact->GetPoint1();
        PhVector carPos;
        if (obj0->m_unk3C == 2) {
            fn_800B29B4(((PhizCar*)m_contact->m_obj0->m_unk10), &carPos);
        } else {
            fn_800B29B4(((PhizCar*)m_contact->m_obj1->m_unk10), &carPos);
        }
    }

    // a car against a dynamic object: ignore hits on the far side of the object
    if ((obj0->m_unk3C == 2 && obj1->m_unk3C == 6) || (obj1->m_unk3C == 2 && obj0->m_unk3C == 6)) {
        bool pushable = false;
        if (obj0->m_unk3C == 2) {
            if (obj1->m_type == 1 || obj1->m_type == 2) {
                pushable = true;
            }
        } else {
            if (obj0->m_type == 1 || obj0->m_type == 2) {
                pushable = true;
            }
        }
        if (pushable) {
            float normalY = m_contact->m_normal.y;
            PhVector point0 = m_contact->GetPoint0();
            PhVector point1 = m_contact->GetPoint1();
            PhVector carPos;
            float px, py, pz;
            float ox, oy, oz;
            if (obj0->m_unk3C == 2) {
                fn_800B29B4(((PhizCar*)m_contact->m_obj0->m_unk10), &carPos);
                px = point1.x - carPos.x;
                py = point1.y - carPos.y;
                pz = point1.z - carPos.z;
                ox = obj1->m_pos.x - carPos.x;
                oy = obj1->m_pos.y - carPos.y;
                oz = obj1->m_pos.z - carPos.z;
            } else {
                fn_800B29B4(((PhizCar*)m_contact->m_obj1->m_unk10), &carPos);
                px = point0.x - carPos.x;
                py = point0.y - carPos.y;
                pz = point0.z - carPos.z;
                ox = obj0->m_pos.x - carPos.x;
                oy = obj0->m_pos.y - carPos.y;
                oz = obj0->m_pos.z - carPos.z;
            }
            float objDist = sqrtf(ox * ox + oy * oy + oz * oz);
            float pointDist = sqrtf(px * px + py * py + pz * pz);
            if (pointDist > objDist && PhAbs(normalY) < 0.5f) {
                m_contact->m_valid = false;
                return;
            }
        }
    }

    // obj0 is the static world, obj1 a car
    if (static0) {
        PhVector point0 = m_contact->GetPoint0();
        PhVector point1 = m_contact->GetPoint1();
        float depth = m_contact->m_depth;
        PhVector normal = m_contact->m_normal;
        PhizCar* car = ((PhizCar*)m_contact->m_obj0->m_unk10);
        car->m_touched = true;
        float carX = car->m_pos.x;
        float carY = car->m_pos.y;
        float carZ = car->m_pos.z;
        PhParticle* dyn = car->m_owner->m_dyn;
        rmt::Matrix mat;
        dyn->GetScaledTransform(&mat);
        bool above = true;
        bool floor = normal.x * mat.m[1][0] + normal.y * mat.m[1][1] + normal.z * mat.m[1][2] <
                     0.259f;
        if (obj1->m_unk3C == 4 && obj1->m_type == 4) {
            float best = 0.0f;
            PhVector worldUp(0.0f, 1.0f, 0.0f);
            float top = obj1->m_pos.y;
            float bestY;
            int bestAxis;
            for (int i = 0; i < 3; i++) {
                PhVector axis = ((PhOBBox*)obj1)->m_axes[i];
                axis.Normalize();
                float up = Dot(axis, worldUp);
                if (up < 0.0f) {
                    up *= -1.0f;
                    axis.x *= -1.0f;
                    axis.y *= -1.0f;
                    axis.z *= -1.0f;
                }
                if (up > best) {
                    best = up;
                    bestY = axis.y;
                    bestAxis = i;
                }
            }
            bestY *= ((float*)&((PhOBBox*)obj1)->m_halfExtents)[bestAxis];
            top += bestY;
            if (top < carY + car->m_height) {
                above = false;
            }
        }
        if (floor && above) {
            if (!m_staticHit) {
                PhCollEl* carObj = dyn->m_collEl;
                PhVector pos;
                dyn->GetPosition(&pos);
                if (normal.x * (pos.x - carX) + normal.y * (pos.y - carY) +
                        normal.z * (pos.z - carZ) <
                    0.0f) {
                    m_contact->m_valid = false;
                    return;
                }
                m_contact->Set(carObj, &pos, obj1, &point1, &normal, depth);
                m_staticHit = true;
                keep = false;
            } else {
                m_contact->m_valid = false;
                return;
            }
        } else {
            if (obj1->m_unk3C == 4) {
#ifdef PORT
                fn_800B54AC(car, &normal, depth, m_contact->m_obj0->m_param->m_margin,
                            m_contact->m_obj1->m_param->m_margin, &point0, &point1, 4);
#else
                fn_800B54AC(car, &normal, &point0, &point1, 4, depth,
                            m_contact->m_obj0->m_param->m_margin, m_contact->m_obj1->m_param->m_margin);
#endif
            } else {
#ifdef PORT
                fn_800B54AC(car, &normal, depth, m_contact->m_obj0->m_param->m_margin,
                            m_contact->m_obj1->m_param->m_margin, &point0, &point1, 6);
#else
                fn_800B54AC(car, &normal, &point0, &point1, 6, depth,
                            m_contact->m_obj0->m_param->m_margin, m_contact->m_obj1->m_param->m_margin);
#endif
            }
            m_contact->m_valid = false;
            return;
        }
    }

    // obj1 is the static world, obj0 a car
    if (static1) {
        PhCollEl* other = m_contact->m_el0;
        PhVector point0 = m_contact->GetPoint0();
        PhVector point1 = m_contact->GetPoint1();
        float depth = m_contact->m_depth;
        PhVector normal = m_contact->m_normal;
        PhizCar* car = ((PhizCar*)m_contact->m_obj1->m_unk10);
        car->m_touched = true;
        float carX = car->m_pos.x;
        float carY = car->m_pos.y;
        float carZ = car->m_pos.z;
        PhVector n = normal;
        n.x *= -1.0f;
        n.y *= -1.0f;
        n.z *= -1.0f;
        PhParticle* dyn = car->m_owner->m_dyn;
        rmt::Matrix mat;
        dyn->GetScaledTransform(&mat);
        bool above = true;
        bool floor = n.x * mat.m[1][0] + n.y * mat.m[1][1] + n.z * mat.m[1][2] < 0.259f;
        if (obj0->m_unk3C == 4 && obj0->m_type == 4) {
            float best = 0.0f;
            PhVector worldUp(0.0f, 1.0f, 0.0f);
            float top = obj0->m_pos.y;
            float bestY;
            int bestAxis;
            for (int i = 0; i < 3; i++) {
                float axisY = ((PhOBBox*)obj0)->m_axes[i].y;
                float up = Dot(((PhOBBox*)obj0)->m_axes[i], worldUp);
                if (up < 0.0f) {
                    up *= -1.0f;
                    axisY *= -1.0f;
                }
                if (up > best) {
                    best = up;
                    bestY = axisY;
                    bestAxis = i;
                }
            }
            bestY *= ((float*)&((PhOBBox*)obj0)->m_halfExtents)[bestAxis];
            top += bestY;
            if (top < carY + car->m_height) {
                above = false;
            }
        }
        if (floor && above) {
            if (!m_staticHit) {
                PhCollEl* carObj = dyn->m_collEl;
                PhVector pos;
                dyn->GetPosition(&pos);
                if (n.x * (pos.x - carX) + n.y * (pos.y - carY) + n.z * (pos.z - carZ) < 0.0f) {
                    m_contact->m_valid = false;
                    return;
                }
                m_contact->Set(other, &point0, carObj, &pos, &normal, depth);
                m_staticHit = true;
                keep = false;
            } else {
                m_contact->m_valid = false;
                return;
            }
        } else {
            if (obj0->m_unk3C == 4) {
#ifdef PORT
                fn_800B54AC(car, &n, depth, m_contact->m_obj1->m_param->m_margin,
                            m_contact->m_obj0->m_param->m_margin, &point1, &point0, 4);
#else
                fn_800B54AC(car, &n, &point1, &point0, 4, depth,
                            m_contact->m_obj1->m_param->m_margin, m_contact->m_obj0->m_param->m_margin);
#endif
            } else {
#ifdef PORT
                fn_800B54AC(car, &n, depth, m_contact->m_obj1->m_param->m_margin,
                            m_contact->m_obj0->m_param->m_margin, &point1, &point0, 6);
#else
                fn_800B54AC(car, &n, &point1, &point0, 6, depth,
                            m_contact->m_obj1->m_param->m_margin, m_contact->m_obj0->m_param->m_margin);
#endif
            }
            m_contact->m_valid = false;
            return;
        }
    }

    // a car against a box: push the car off walls it scrapes or glances
    PhCollEl* a = m_contact->m_el0;
    PhCollEl* b = m_contact->m_el1;
    if ((a->m_unk3C == 2 && b->m_unk3C == 4) || (a->m_unk3C == 4 && b->m_unk3C == 2)) {
        PhOBBox* box;
        int boxType;
        PhizCar* car;
        float nx, ny, nz;
        if (a->m_unk3C == 2) {
            box = (PhOBBox*)b;
            boxType = b->m_type;
            car = ((PhizCar*)m_contact->m_obj0->m_unk10);
            nx = m_contact->m_normal.x;
            ny = m_contact->m_normal.y;
            nz = m_contact->m_normal.z;
        } else {
            box = (PhOBBox*)a;
            nx = m_contact->m_normal.x * -1.0f;
            ny = m_contact->m_normal.y * -1.0f;
            nz = m_contact->m_normal.z * -1.0f;
            car = ((PhizCar*)m_contact->m_obj1->m_unk10);
            boxType = a->m_type;
        }
        rmt::Matrix mat;
        car->m_dyn->GetScaledTransform(&mat);
        float rx = mat.m[0][0];
        float ry = mat.m[0][1];
        float rz = mat.m[0][2];
        PhVector worldUp(0.0f, 1.0f, 0.0f);
        float up = worldUp.x * nx + worldUp.y * ny + worldUp.z * nz;
        if (up < 0.1736f && up > -0.1736f) {
            float fwd = nx * mat.m[2][0] + ny * mat.m[2][1] + nz * mat.m[2][2];
            if (boxType == 4 && fwd < -0.866f) {
                float along0 = mat.m[2][0] * box->m_axes[0].x + mat.m[2][1] * box->m_axes[0].y +
                               mat.m[2][2] * box->m_axes[0].z;
                float along2 = mat.m[2][0] * box->m_axes[2].x + mat.m[2][1] * box->m_axes[2].y +
                               mat.m[2][2] * box->m_axes[2].z;
                int axis;
                if (PhAbs(along0) > PhAbs(along2)) {
                    axis = 2;
                } else {
                    axis = 0;
                }
                PhVector carPos;
                fn_800B29B4(car, &carPos);
                float dx = carPos.x - box->m_pos.x;
                float dy = carPos.y - box->m_pos.y;
                float dz = carPos.z - box->m_pos.z;
                if (PhAbs(dx * box->m_axes[axis].x + dy * box->m_axes[axis].y +
                          dz * box->m_axes[axis].z) > box->m_halfExtents[axis]) {
                    if (rx * dx + ry * dy + rz * dz < 0.0f) {
                        rx *= -1.0f;
                        ry *= -1.0f;
                        rz *= -1.0f;
                    }
                    float scale = car->m_scrapeScale;
                    rx *= scale;
                    ry *= scale;
                    rz *= scale;
                    car->m_pushed = true;
                    car->m_push.x = rx;
                    car->m_push.y = ry;
                    car->m_push.z = rz;
                    car->m_wallScrape = true;
                }
            } else if (fwd < 0.0f && fwd > -0.7071f) {
                if (rx * nx + ry * ny + rz * nz < 0.0f) {
                    rx *= -1.0f;
                    ry *= -1.0f;
                    rz *= -1.0f;
                }
                float scale = PhAbs(fwd * car->m_glanceScale);
                rx *= scale;
                ry *= scale;
                rz *= scale;
                car->m_pushed = true;
                car->m_push.x = rx;
                car->m_push.y = ry;
                car->m_push.z = rz;
                car->m_wallGlance = true;
            }
        }
    }

    // breakables: break them, and give a slow car a little hop
    bool boost = false;
    if (a->m_unk3C == 5 || b->m_unk3C == 5) {
        float nx = m_contact->m_normal.x;
        float ny = m_contact->m_normal.y;
        float nz = m_contact->m_normal.z;
        bool breakable1 = true;
        if (a->m_unk3C == 5) {
            a->m_owner->SetType(0xC);
            a->fn_801285C4(6);
            nx *= -1.0f;
            ny *= -1.0f;
            nz *= -1.0f;
        } else {
            b->m_owner->SetType(0xC);
            b->fn_801285C4(6);
            breakable1 = false;
        }
        if (a->m_unk3C == 2 || b->m_unk3C == 2) {
            PhizCar* car;
            if (a->m_unk3C == 2) {
                car = ((PhizCar*)m_contact->m_obj0->m_unk10);
            } else {
                car = ((PhizCar*)m_contact->m_obj1->m_unk10);
            }
            PhVector& vel = car->m_dyn->m_velocity;
            if (sqrtf(vel.x * vel.x + vel.y * vel.y + vel.z * vel.z) < 13.0f) {
                float scale = car->m_breakableScale;
                ny *= scale;
                nx *= scale;
                nz *= scale;
                if (ny > 2.0f) {
                    ny = 2.0f;
                }
                if (ny < 0.0f) {
                    ny = 0.0f;
                }
                car->m_breakableHit = true;
                car->m_push.x = nx;
                car->m_push.y = ny;
                car->m_push.z = nz;
            } else {
                boost = true;
            }
        } else {
            PhParticle* user0 = (PhParticle*)a->m_owner;
            user0->SetType(0xC);
            PhParticle* user1 = (PhParticle*)b->m_owner;
            user1->SetType(0xC);
            nx *= 30.0f;
            ny *= 30.0f;
            nz *= 30.0f;
            if (breakable1) {
                user1->m_velocity.x = nx;
                user1->m_velocity.y = ny;
                user1->m_velocity.z = nz;
            } else {
                user0->m_velocity.x = nx;
                user0->m_velocity.y = ny;
                user0->m_velocity.z = nz;
            }
        }
    }

    m_point0 = m_contact->GetPoint0();
    m_point1 = m_contact->GetPoint1();
    bool sameGroup = false;
    bool grouped = false;
    bool bodies = false;
    if (m_contact->m_obj0 && m_contact->m_obj1) {
        bodies = true;
    }
    if (bodies && m_contact->m_obj0->GetParent()) {
        grouped = true;
    }
    if (grouped) {
        PhBasicObj* group = m_contact->m_obj1->GetParent();
        if (m_contact->m_obj0->GetParent() == group) {
            sameGroup = true;
        }
    }
    m_sameGroup = sameGroup;
    m_vel0 = fn_8012C874(m_contact->m_obj0, &m_point0);
    m_vel1 = fn_8012C874(m_contact->m_obj1, &m_point1);
    m_relVel.x = m_vel0.x - m_vel1.x;
    m_relVel.y = m_vel0.y - m_vel1.y;
    m_relVel.z = m_vel0.z - m_vel1.z;
    m_normalVel = m_relVel.x * m_contact->m_normal.x + m_relVel.y * m_contact->m_normal.y +
                  m_relVel.z * m_contact->m_normal.z;
    if (m_normalVel >= -0.000001f) {
        *m_contact = saved;
        m_contact->m_valid = false;
        return;
    }

    fn_8012C030(m_contact->m_obj0, m_contact->m_obj1, &m_point0, &m_contact->m_mat1);
    fn_8012C030(m_contact->m_obj1, m_contact->m_obj0, &m_point1, &m_contact->m_mat2);
    m_unk54 = fn_8012C850();
    bool boosted = boost;
    m_done = false;
    bool done1 = false;
    bool done0;
    do {
        PhVector impulse;
        fn_8012C108(&impulse, &m_contact->m_depth);
        if (boosted) {
            impulse.x *= 1.3f;
            impulse.y *= 1.3f;
            impulse.z *= 1.3f;
        }
        done0 = PhCollSolver::fn_8012BF64(m_contact->m_obj0, m_contact->m_obj1, &m_point0,
                                          &m_contact->m_mat1, &impulse);
        if (done0) {
            impulse.x *= -1.0f;
            impulse.y *= -1.0f;
            impulse.z *= -1.0f;
            done1 = PhCollSolver::fn_8012BF64(m_contact->m_obj1, m_contact->m_obj0, &m_point1,
                                              &m_contact->m_mat2, &impulse);
        }
    } while (!done0 || !done1);
    fn_8012C0D0(m_contact->m_obj0, m_unk5A);
    fn_8012C0D0(m_contact->m_obj1, m_unk5A);
    if (m_firstPass && m_normalVel < -0.5f) {
        PhVector point = m_contact->GetPoint0();
        rmt::Vector pos = *(rmt::Vector*)&point;
        m_sim->OnCollision((PhObj*)a, (PhObj*)b, &pos, m_normalVel);
    }
    *m_contact = saved;
    m_contact->m_valid = keep;
}

// 0x80090CD0
// @rename 0x80090CD0 __sinit_PhizAICollSolver_cpp
// @rename 0x80090D0C GetParent__10PhBasicObjFv
