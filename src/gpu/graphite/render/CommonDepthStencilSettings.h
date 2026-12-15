/*
 * Copyright 2022 Google LLC
 *
 * Use of this source code is governed by a BSD-style license that can be
 * found in the LICENSE file.
 */

#ifndef skgpu_graphite_render_CommonDepthStencilSettings_DEFINED
#define skgpu_graphite_render_CommonDepthStencilSettings_DEFINED

#include "src/gpu/graphite/DrawTypes.h"

namespace skgpu::graphite {

/**
 * DepthStencilSettings reusable by RenderSteps that can shade directly in a single pass, using
 * LESS or LEQUAL depth tests depending on if they allow self-intersections.
 */

static constexpr DepthStencilSettings kDirectDepthLessPass = {
        /*front=*/       {},
        /*back=*/        {},
        /*stencilRef=*/  0,
        /*stencilTest=*/ false,
        /*depthCompare=*/CompareOp::kLess,
        /*depthTest=*/   true,
        /*depthWrite=*/  true
};

static constexpr DepthStencilSettings kDirectDepthLEqualPass = {
        /*front=*/       {},
        /*back=*/        {},
        /*stencilRef=*/  0,
        /*stencilTest=*/ false,
        /*depthCompare=*/CompareOp::kLEqual,
        /*depthTest=*/   true,
        /*depthWrite=*/  true
};

/**
 * DepthStencilSettings for text: glyph quads of one draw overlap and must all blend, and a glyph
 * never occludes anything (its mask is always coverage), so text tests depth, for clips and for
 * the opaque draws above it, and never writes it.
 *
 * Writing it made each glyph test against the glyphs of its own draw drawn before it, at the same
 * depth. That only passes while the depth every quad rasterizes is bit-identical, which holds
 * without perspective (w is 1) and not with it: a vertex's depth is `depth * w`, divided by w
 * again by the rasterizer, and that round trip is off by a unit in the last place for many w.
 * A 16-bit depth attachment rounds that away and a 24-bit one keeps it, and a multisampled pass
 * always has the latter (RenderPassDesc picks a depth-and-stencil format for it). So beside any
 * tessellated path or clip, a glyph lost the part of its quad that overlapped an earlier
 * glyph's, in strips that moved with the transform.
 */
static constexpr DepthStencilSettings kTextDepthLEqualPass = {
        /*front=*/       {},
        /*back=*/        {},
        /*stencilRef=*/  0,
        /*stencilTest=*/ false,
        /*depthCompare=*/CompareOp::kLEqual,
        /*depthTest=*/   true,
        /*depthWrite=*/  false
};

/**
 * "stencil" pass DepthStencilSettings reusable for RenderSteps following some form of
 * stencil-then-cover multi-pass algorithm.
 */

// Increments stencil value on clockwise triangles. Used for "winding" fill.
constexpr DepthStencilSettings::Face kIncrementCW = {
        /*stencilFail=*/   StencilOp::kKeep,
        /*depthFail=*/     StencilOp::kKeep,
        /*dsPass=*/        StencilOp::kIncWrap,
        /*compare=*/       CompareOp::kAlways,
        /*readMask=*/      0xffffffff,
        /*writeMask=*/     0xffffffff
};

// Decrements stencil value on counterclockwise triangles. Used for "winding" fill.
constexpr DepthStencilSettings::Face kDecrementCCW = {
        /*stencilFail=*/   StencilOp::kKeep,
        /*depthFail=*/     StencilOp::kKeep,
        /*dsPass=*/        StencilOp::kDecWrap,
        /*compare=*/       CompareOp::kAlways,
        /*readMask=*/      0xffffffff,
        /*writeMask=*/     0xffffffff
};

// Increments the stencil value whenever a triangle is encountered. Used for storing a stroked
// path in the stencil buffer.
static constexpr DepthStencilSettings::Face kIncrementAlways = {
        /*stencilFail=*/   StencilOp::kKeep,
        /*depthFail=*/     StencilOp::kKeep,
        /*dsPass=*/        StencilOp::kIncClamp,
        /*compare=*/       CompareOp::kAlways,
        /*readMask=*/      0xffffffff,
        /*writeMask=*/     0xffffffff
};

// Toggles the bottom stencil bit. Used for "even-odd" fill.
constexpr DepthStencilSettings::Face kToggle = {
        /*stencilFail=*/   StencilOp::kKeep,
        /*depthFail=*/     StencilOp::kKeep,
        /*dsPass=*/        StencilOp::kInvert,
        /*compare=*/       CompareOp::kAlways,
        /*readMask=*/      0xffffffff,
        /*writeMask=*/     0x00000001
};

// Stencil settings to use for a standard Redbook "stencil" pass corresponding to a "winding"
// fill rule (regular or inverse is selected by a follow-up pass).
constexpr DepthStencilSettings kWindingStencilPass = {
        /*front=*/       kIncrementCW,
        /*back=*/        kDecrementCCW,
        /*stencilRef=*/  0,
        /*stencilTest=*/ true,
        /*depthCompare=*/CompareOp::kLess,
        /*depthTest=*/   true,
        /*depthWrite=*/  false // The depth write will be handled by the covering pass
};

// Stencil settings to use for a standard Redbook "stencil" pass corresponding to an "even-odd"
// fill rule (regular or inverse is selected by a follow-up pass).
constexpr DepthStencilSettings kEvenOddStencilPass = {
        /*front=*/       kToggle,
        /*back=*/        kToggle,
        /*stencilRef=*/  0,
        /*stencilTest=*/ true,
        /*depthCompare=*/CompareOp::kLess,
        /*depthTest=*/   true,
        /*depthWrite=*/  false // The depth write will be handled by the covering pass
};

// Stencil settings to use for always stenciling out any triangle encountered, useful for stroked
// paths.
static constexpr DepthStencilSettings kIncrementStencilPass = {
        /*front=*/       kIncrementAlways,
        /*back=*/        kIncrementAlways,
        /*stencilRef=*/  0,
        /*stencilTest=*/ true,
        /*depthCompare=*/CompareOp::kLess,
        /*depthTest=*/   true,
        /*depthWrite=*/  false // The depth write will be handled by the covering pass
};

/**
 * "cover" pass DepthStencilSettings reusable for RenderSteps following some form of
 * stencil-then-cover multi-pass algorithm.
 */

// Resets non-zero bits to 0, passes when not zero. We set depthFail to kZero because if we
// encounter that case, the kNotEqual=0 stencil test passed, so it does need to be set back to 0
// and the dsPass op won't be run. In practice, since the stencil steps will fail the same depth
// test, the stencil value will likely not be non-zero, but best to be explicit.
constexpr DepthStencilSettings::Face kPassNonZero = {
        /*stencilFail=*/   StencilOp::kKeep,
        /*depthFail=*/     StencilOp::kZero,
        /*dsPass=*/        StencilOp::kZero,
        /*compare=*/       CompareOp::kNotEqual,
        /*readMask=*/      0xffffffff,
        /*writeMask=*/     0xffffffff
};

 // Resets non-zero bits to 0, passes when zero.
constexpr DepthStencilSettings::Face kPassZero = {
        /*stencilFail=*/   StencilOp::kZero,
        /*depthFail=*/     StencilOp::kKeep,
        /*dsPass=*/        StencilOp::kKeep,
        /*compare=*/       CompareOp::kEqual,
        /*readMask=*/      0xffffffff,
        /*writeMask=*/     0xffffffff
};

// Stencil settings to use for a standard Redbook "cover" pass for a regular fill, assuming that the
// stencil buffer has been modified by either kWindingStencilPass or kEvenOddStencilPass.
constexpr DepthStencilSettings kRegularCoverPass = {
        /*front=*/       kPassNonZero,
        /*back=*/        kPassNonZero,
        /*stencilRef=*/  0,
        /*stencilTest=*/ true,
        /*depthCompare=*/CompareOp::kLess,
        /*depthTest=*/   true,
        /*depthWrite=*/  true
};

// Stencil settings to use for a standard Redbook "cover" pass for inverse fills, assuming that the
// stencil buffer has been modified by either kWindingStencilPass or kEvenOddStencilPass.
constexpr DepthStencilSettings kInverseCoverPass = {
        /*front=*/       kPassZero,
        /*back=*/        kPassZero,
        /*stencilRef=*/  0,
        /*stencilTest=*/ true,
        /*depthCompare=*/CompareOp::kLess,
        /*depthTest=*/   true,
        /*depthWrite=*/  true
};

}  // namespace skgpu::graphite

#endif // skgpu_graphite_render_CommonDepthStencilSettings_DEFINED
