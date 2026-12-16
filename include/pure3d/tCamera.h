#ifndef PURE3D_TCAMERA_H
#define PURE3D_TCAMERA_H

// pure3d tCamera (camera TU, .text 0x80141AF4-0x80142780 with tCameraLoader).
// vtable 0x8024DE6C, size 0xEC. Two 4x4 matrices: m_worldToCamera (0x68) is recomputed from
// m_cameraToWorld (0xA8) by UpdateMatrices() (InvertOrtho) whenever m_valid is false; derived
// cameras (tPointCamera, tVectorCamera) override UpdateMatrices and clear m_valid in their setters.
#include "pure3d/tEntity.h"
#include "radmath/radmath.hpp"

// A frustum side plane (normal through the camera origin; the fourth word is unused here).
struct tCameraPlane {
    struct {
        float x, y, z;
    } n;     // 0x0
    float d; // 0xC
};

class tCamera : public tEntity {
public:
    tCamera();
    virtual ~tCamera();
    virtual void SetFOV(float fov, float aspect);                                // 0x0C
    virtual void GetFOV(float* fov, float* aspect);                              // 0x10
    virtual void SetNearPlane(float nearPlane);                                  // 0x14
    virtual float GetNearPlane();                                                // 0x18
    virtual void SetFarPlane(float farPlane);                                    // 0x1C
    virtual float GetFarPlane();                                                 // 0x20
    virtual const rmt::Matrix* GetWorldToCameraMatrix();                         // 0x24
    virtual const rmt::Matrix* GetCameraToWorldMatrix();                         // 0x28
    virtual void CameraToWorld(const rmt::Vector& in, rmt::Vector* out);         // 0x2C
    virtual void WorldToCamera(const rmt::Vector& in, rmt::Vector* out);         // 0x30
    virtual bool CameraToView(const rmt::Vector& in, rmt::Vector* out);          // 0x34
    virtual bool WorldToView(const rmt::Vector& in, rmt::Vector* out);           // 0x38
    virtual bool PointVisible(const rmt::Vector& p);                             // 0x3C camera space
    virtual bool SphereVisible(const rmt::Vector& centre, float radius);         // 0x40 camera space
    virtual bool WorldPointVisible(const rmt::Vector& p);                        // 0x44
    virtual bool WorldSphereVisible(const rmt::Vector& centre, float radius);    // 0x48
    virtual unsigned int ClipCode(const rmt::Vector& p);                         // 0x4C
    virtual void GetWorldToCameraTranslation(rmt::Vector* out);                  // 0x50
    virtual void SetCameraToWorldMatrix(const rmt::Matrix& m);                   // 0x54
    virtual void SetProjection();                                                // 0x58 pushes to pddi
    virtual void UpdateMatrices();                                               // 0x5C

    tCameraPlane m_planes[4];     // 0x10 left, right, bottom, top
    float m_fov;                  // 0x50
    float m_aspect;               // 0x54
    float m_near;                 // 0x58
    float m_far;                  // 0x5C
    float m_scaleX;               // 0x60
    float m_scaleY;               // 0x64
    rmt::Matrix m_worldToCamera;  // 0x68
    rmt::Matrix m_cameraToWorld;  // 0xA8
    bool m_valid;                 // 0xE8
#ifdef PORT
    // 0xE9-0xEC is tail padding: CodeWarrior never reuses it, GCC would.
    unsigned char port_tailE9[3];
#endif
};

#endif
