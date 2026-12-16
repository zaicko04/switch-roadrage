// UNIT-NOTE: the tCompoundMesh TU: .text 0x8016A570-0x8016B028 (the next function, 0x8016B028, is
// the tCompositeDrawable ctor and starts the tCompositeDrawable TU), .data 0x80252910-0x80252BC0,
// .sdata2 0x802AB9B0-0x802AB9C0.
#define PURE3D_TCHUNKFILE_IMPL
#include "pure3d/tCompoundMesh.h"
#include "pure3d/tChunkFile.h"
#include "pure3d/tEntityStore.h"
#include "pure3d/tMatrixStack.h"
#include "pure3d/tPose.h"

// TODO(header): DebugStream (game/DebugStream.cpp)
class DebugStream {
public:
    DebugStream& operator<<(const char* s);
    DebugStream& operator<<(int i);
};
DebugStream& fn_8013FE4C(int channel);
// end TODO(header)

inline tMatrixStack* p3dStack() {
    tMatrixStack* stack = p3dContext()->GetMatrixStack(0);
    return stack;
}

// 0x8016A570
tCompoundMesh::~tCompoundMesh() {
    for (int i = 0; i < m_count; i++) {
        tRefCounted::Release(m_elements[i].drawable);
    }
    delete[] m_elements;
    tRefCounted::Release(m_skeleton);
}

// 0x8016A638
void tCompoundMesh::Display(tPose* pose) {
    if (pose) {
        pose->Evaluate(0);
        for (int i = 0; i < m_count; i++) {
            if (m_elements[i].drawable && m_elements[i].visible) {
                p3dStack()->Push();
                tPose::Joint* joint = pose->GetJoint(m_elements[i].joint);
                p3dStack()->Multiply(joint->worldMatrix);
                m_elements[i].drawable->Display();
                p3dStack()->Pop();
            }
        }
    }
}

// 0x8016A74C
tCompoundMeshLoader::tCompoundMeshLoader() : tSimpleChunkHandler(0x4510) {}

// 0x8016A7A8
// NONMATCHING: stack layout (frame 8 bytes larger in ours, local slots shifted)
tEntity* tCompoundMeshLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[128];
    char skeletonName[128];
    file->GetPString(name);
    file->GetPString(skeletonName);
    int count = file->GetLong();
    if (count < 1) {
        fn_8013FE4C(0) << "tCompoundMeshLoader - skipping compoundmesh: " << name << " because nNode < 1" << 0;
        m_status = 1;
        return 0;
    }

    tCompoundMesh* mesh = new tCompoundMesh(count);
    mesh->SetName(name);
    mesh->m_skeleton = store->FindUID<tSkeleton>(tName::MakeUID(skeletonName));
    if (mesh->m_skeleton) {
        mesh->m_skeleton->AddRef();
    }

    int n = 0;
    while (file->ChunksRemaining()) {
        file->BeginChunk();
        if (file->GetCurrentID() == 0x4511) {
            file->GetPString(name);
            mesh->m_elements[n].uid = tName::MakeUID(name);
            mesh->m_elements[n].joint = file->GetLong();
            file->GetPString(name);
            mesh->m_elements[n].drawable = store->FindUID<tDrawable>(tName::MakeUID(name));
            if (mesh->m_elements[n].drawable) {
                mesh->m_elements[n].drawable->AddRef();
            }
            mesh->m_elements[n].visible = file->GetLong() == 1;
            n++;
        }
        file->EndChunk();
    }

    rmt::Matrix identity;
    identity.Identity();
    mesh->GetPose()->Evaluate(&identity);

    float cx = 0.0f;
    float cy = 0.0f;
    float cz = 0.0f;
    int i;
    int numCentres = 0;
    for (i = 0; i < mesh->m_count; i++) {
        if (mesh->m_elements[i].drawable) {
            tSphere sphere;
            mesh->m_elements[i].drawable->GetBoundingSphere(&sphere);
            rmt::Vector c;
            c.x = sphere.m_centre[0];
            c.y = sphere.m_centre[1];
            c.z = sphere.m_centre[2];
            c.Transform(mesh->GetPose()->GetJoint(mesh->m_elements[i].joint)->worldMatrix);
            numCentres++;
            cx += c.x;
            cy += c.y;
            cz += c.z;
        }
    }
    float scale = 1.0f / numCentres;
    cx *= scale;
    cy *= scale;
    cz *= scale;

    float radius = 0.0f;
    for (i = 0; i < mesh->m_count; i++) {
        if (mesh->m_elements[i].drawable) {
            tSphere sphere;
            mesh->m_elements[i].drawable->GetBoundingSphere(&sphere);
            rmt::Vector c;
            c.x = sphere.m_centre[0];
            c.y = sphere.m_centre[1];
            c.z = sphere.m_centre[2];
            c.Transform(mesh->GetPose()->GetJoint(mesh->m_elements[i].joint)->worldMatrix);
            c.x -= cx;
            c.y -= cy;
            c.z -= cz;
            float r = sphere.m_radius + c.Magnitude();
            if (r > radius) {
                radius = r;
            }
        }
    }

    float minX = cx;
    float minY = cy;
    float minZ = cz;
    float maxX = cx;
    float maxY = cy;
    float maxZ = cz;
    for (i = 0; i < mesh->m_count; i++) {
        if (mesh->m_elements[i].drawable) {
            tSphere sphere;
            mesh->m_elements[i].drawable->GetBoundingSphere(&sphere);
            rmt::Vector c;
            c.x = sphere.m_centre[0];
            c.y = sphere.m_centre[1];
            c.z = sphere.m_centre[2];
            float r = sphere.m_radius;
            c.Transform(mesh->GetPose()->GetJoint(mesh->m_elements[i].joint)->worldMatrix);
            // the y/z mix-ups are in the original
            if (c.x + r > maxX) {
                maxX = c.x + r;
            }
            if (c.y + r > maxY) {
                maxY = c.z + r;
            }
            if (c.z + r > maxZ) {
                maxZ = c.y + r;
            }
            if (c.x - r < minX) {
                minX = c.x - r;
            }
            if (c.y - r < minY) {
                minY = c.z - r;
            }
            if (c.z - r < minZ) {
                minZ = c.y - r;
            }
        }
    }

    mesh->m_sphere.m_centre[0] = cx;
    mesh->m_sphere.m_centre[1] = cy;
    mesh->m_sphere.m_centre[2] = cz;
    mesh->m_sphere.m_radius = radius;
    mesh->m_box.m_low[0] = minX;
    mesh->m_box.m_low[1] = minY;
    mesh->m_box.m_low[2] = minZ;
    mesh->m_box.m_high[0] = maxX;
    mesh->m_box.m_high[1] = maxY;
    mesh->m_box.m_high[2] = maxZ;
    return mesh;
}

// @rename 0x8016AF24 __dt__19tCompoundMeshLoaderFv
// @rename 0x8016AFA8 Display__13tCompoundMeshFv
// @rename 0x8016AFC8 GetBoundingBox__13tCompoundMeshFP6tBox3D
// @rename 0x8016AFFC GetBoundingSphere__13tCompoundMeshFP7tSphere
// @rename 0x8016B020 @16@GetPose__13tDrawablePoseFv
