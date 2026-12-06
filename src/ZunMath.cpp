// these functions were moved here because of a
// circular dependency between GfxInterface and ZunMath headers

// ZunMath uses the GfxBackend instance to manipulate viewport and depth range
// while GfxInterface uses ZunMatrix for SetTransformMatrix

// (unfortunately this also means that inverseViewportMatrix is no longer inlined)

#include "ZunMath.hpp"
#include "GameWindow.hpp"
#include <cmath>
#include <3ds.h>
#include <SDL2/SDL.h>

#define PIXEL_OFFSET 22.0f

#define PI_F 3.14159265
#define PI2_F PI_F * 2
#define PISQR PI_F*PI_F
#define PI_2_F   1.57079632f
#define PI_4_F    0.78539816f
#define INV_TWO_PI 0.15915494f
float ApproxAtan(float z)
{
    const float n1 = 0.97239411f;
    const float n2 = -0.19194795f;
    return (n1 + n2 * z * z) * z;
}
//https://www.dsprelated.com/showarticle/1052.php

f32 FastAtan2(f32 y, f32 x)
{
    //u64 start = svcGetSystemTick();
    float abs_y = fabsf(y) + 1e-10f;
    float r = (x - copysignf(abs_y, x)) / (abs_y + fabsf(x));
    float angle = PI_2_F - copysignf(PI_4_F, x);
    
    // Cubic polynomial approximation
    angle += (0.1963f * r * r - 0.9817f) * r;
    //u64 after = svcGetSystemTick();

    //printf("atan2: %.3f us\n",((double)(after - start) *1000.0f / SYSCLOCK_ARM11)*1000.0f);

    return (f32)copysignf(angle, y);
}

//constexpr int TABLE_SIZE = 2048;
// #define LUT_SIZE 2048
// #define LUT_MASK (LUT_SIZE - 1)
// #define QUARTER_CIRCLE (LUT_SIZE / 4)
// static f32 sinTable[LUT_SIZE];

void InitTrigTable()
{
    for (int i = 0; i < LUT_SIZE; ++i) {
        f32 angle =(2.0f * M_PI * i) / (f32)LUT_SIZE;

        sinTable[i] = std::sin(angle);
    }
}

f32 FastSin_LUT(f32 angle)
{
    f32 scaled = (angle) * ((f32)LUT_SIZE / (PI2_F));
    return sinTable[(int)scaled & LUT_MASK];
}

f32 FastCos_LUT(f32 angle){
    f32 scaled = (angle) * ((f32)LUT_SIZE / (PI2_F));
    return sinTable[((int)scaled + QUARTER_CIRCLE) & LUT_MASK];
}

f32 FastSin_Poly(f32 angle){
    angle -= PI2_F * std::floor((angle + PI_F) * INV_TWO_PI);

    constexpr f32 B = 4.0f / PI_F;
    constexpr f32 C = -4.0f / (PISQR);
    constexpr f32 P = 0.225f; // Extra precision weight

    f32 y = B * angle + C * angle * std::fabs(angle);
    return P * (y * std::fabs(y) - y) + y;
}

f32 FastCos_Poly(f32 angle){
    return FastSin_Poly(angle + (PI_F * 0.5f));
}

void ZunViewport::Set() const
{
    g_GfxBackend->SetViewport(this->x * WIDTH_RESOLUTION_SCALE + VIEWPORT_OFF_X,
                              (GAME_WINDOW_HEIGHT_REAL - ((this->y + this->height) * HEIGHT_RESOLUTION_SCALE)) -
                                  VIEWPORT_OFF_Y,
                              this->width * WIDTH_RESOLUTION_SCALE, this->height * HEIGHT_RESOLUTION_SCALE);
    g_GfxBackend->SetDepthRange(this->minZ, this->maxZ);
}

void ZunViewport::Get()
{
    u32 viewPortGet[4];
    f32 depthRangeGet[2];

    g_GfxBackend->GetViewport(viewPortGet);
    g_GfxBackend->GetDepthRange(depthRangeGet);

    this->x = (viewPortGet[0] - VIEWPORT_OFF_X) / WIDTH_RESOLUTION_SCALE;
    this->y = (viewPortGet[1] - VIEWPORT_OFF_Y) / HEIGHT_RESOLUTION_SCALE;
    this->width = viewPortGet[2] / WIDTH_RESOLUTION_SCALE;
    this->height = viewPortGet[3] / HEIGHT_RESOLUTION_SCALE;
    this->minZ = depthRangeGet[0];
    this->maxZ = depthRangeGet[1];

    // Convert from OpenGL to D3D conventions
    this->y = GAME_WINDOW_HEIGHT - (this->y + this->height);
}

// Returns a matrix that maps screen coordinates to NDCs. Used for drawing RHW positions,
//   since D3D interprets them has having been already transformed, but OpenGL has no option
//   to prevent transformation

ZunMatrix inverseViewportMatrix()
{
    ZunMatrix inverseMatrix;
    ZunViewport viewport;

    viewport.Get();

    inverseMatrix.Identity();

    // Mappings:
    //   X: [viewport x .. viewport width] -> [-1 .. 1]
    //   Y: [viewport y .. viewport height] -> [1 .. -1] (Axis inverted since NDCs are cartesian)
    //   Z: [0 .. 1] -> [-1 .. 1]. D3D does NOT interpolate this value using the viewport's depth range!
    //                             Therefore we must change our depth range to [0.0 .. 1.0] as well

    // One difference between OpenGL and D3D is that in D3D, pixels are centered on integers, whereas
    //   in OpenGL, they're on half-integer coordinates. Originally, this function finished with a glTranslatef
    //   call to account for this, but OpenGL seems to be very finicky with rasterizing edges on pixel centers,
    //   and most positions in EoSD do use whole integer coordinates for edges (D3D seems to be less
    //   finicky about rasterization). To prevent obvious off-by-one errors with edges in the UI, no accounting
    //   is done for the pixel coordinate discrepancy aside from changing the rounding in DrawOrthographic, if
    //   applied, to use whole integers (OpenGL pixel boundaries), rather than half integers (D3D pixel boundaries).
    //   Graphical output should really be checked thoroughly to make sure nothing (especially in the 3D draw functions)
    //   ends up a half pixel off.

    inverseMatrix.Translate(-1.0f, 1.0f, -1.0f);
    inverseMatrix.Scale(1.0f / (viewport.width / 2.0f), -1.0f / (viewport.height / 2.0f), 2.0f);
    inverseMatrix.Translate(-viewport.x, -viewport.y, 0.0f);

    g_GfxBackend->SetDepthRange(0.0f, 1.0f);

    return inverseMatrix;
}

ZunMatrix inverseViewportMatrixLeft()
{
    ZunMatrix inverseMatrix;
    ZunViewport viewport;

    viewport.Get();

    inverseMatrix.Identity();

    // Mappings:
    //   X: [viewport x .. viewport width] -> [-1 .. 1]
    //   Y: [viewport y .. viewport height] -> [1 .. -1] (Axis inverted since NDCs are cartesian)
    //   Z: [0 .. 1] -> [-1 .. 1]. D3D does NOT interpolate this value using the viewport's depth range!
    //                             Therefore we must change our depth range to [0.0 .. 1.0] as well

    // One difference between OpenGL and D3D is that in D3D, pixels are centered on integers, whereas
    //   in OpenGL, they're on half-integer coordinates. Originally, this function finished with a glTranslatef
    //   call to account for this, but OpenGL seems to be very finicky with rasterizing edges on pixel centers,
    //   and most positions in EoSD do use whole integer coordinates for edges (D3D seems to be less
    //   finicky about rasterization). To prevent obvious off-by-one errors with edges in the UI, no accounting
    //   is done for the pixel coordinate discrepancy aside from changing the rounding in DrawOrthographic, if
    //   applied, to use whole integers (OpenGL pixel boundaries), rather than half integers (D3D pixel boundaries).
    //   Graphical output should really be checked thoroughly to make sure nothing (especially in the 3D draw functions)
    //   ends up a half pixel off.

    f32 separationPixels = 12.0f * osGet3DSliderState();

    // Since the matrix maps viewport coordinates to NDC:
    f32 ndcShift = separationPixels / 400.0f;

    inverseMatrix.Translate(-1.0f, 1.0f, -1.0f);
    inverseMatrix.Scale(1.0f / (viewport.width / 2.0f), -1.0f / (viewport.height / 2.0f), 2.0f);
    inverseMatrix.Translate(-viewport.x, -viewport.y, 0.0f);

    inverseMatrix.m[3][0] += -ndcShift;

    g_GfxBackend->SetDepthRange(0.0f, 1.0f);

    return inverseMatrix;
}
ZunMatrix inverseViewportMatrixRight()
{
    ZunMatrix inverseMatrix;
    ZunViewport viewport;

    viewport.Get();

    inverseMatrix.Identity();

    // Mappings:
    //   X: [viewport x .. viewport width] -> [-1 .. 1]
    //   Y: [viewport y .. viewport height] -> [1 .. -1] (Axis inverted since NDCs are cartesian)
    //   Z: [0 .. 1] -> [-1 .. 1]. D3D does NOT interpolate this value using the viewport's depth range!
    //                             Therefore we must change our depth range to [0.0 .. 1.0] as well

    // One difference between OpenGL and D3D is that in D3D, pixels are centered on integers, whereas
    //   in OpenGL, they're on half-integer coordinates. Originally, this function finished with a glTranslatef
    //   call to account for this, but OpenGL seems to be very finicky with rasterizing edges on pixel centers,
    //   and most positions in EoSD do use whole integer coordinates for edges (D3D seems to be less
    //   finicky about rasterization). To prevent obvious off-by-one errors with edges in the UI, no accounting
    //   is done for the pixel coordinate discrepancy aside from changing the rounding in DrawOrthographic, if
    //   applied, to use whole integers (OpenGL pixel boundaries), rather than half integers (D3D pixel boundaries).
    //   Graphical output should really be checked thoroughly to make sure nothing (especially in the 3D draw functions)
    //   ends up a half pixel off.

    f32 separationPixels = PIXEL_OFFSET * osGet3DSliderState();

    // Since the matrix maps viewport coordinates to NDC:
    f32 ndcShift = separationPixels / 400.0f;

    inverseMatrix.Translate(-1.0f, 1.0f, -1.0f);
    inverseMatrix.Scale(1.0f / (viewport.width / 2.0f), -1.0f / (viewport.height / 2.0f), 2.0f);
    inverseMatrix.Translate(-viewport.x, -viewport.y, 0.0f);

    inverseMatrix.m[3][0]  += ndcShift;

    g_GfxBackend->SetDepthRange(0.0f, 1.0f);

    return inverseMatrix;
}