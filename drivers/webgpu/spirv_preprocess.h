/**************************************************************************/
/*  spirv_preprocess.h                                                    */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#pragma once

#include "core/templates/vector.h"

#include <cstdint>

namespace spirv_preprocess {

// Evaluate OpSpecConstantOp instructions with default values and replace
// them with regular OpConstant instructions. Also converts OpSpecConstant*
// to their non-specialization equivalents and strips SpecId decorations.
Vector<uint8_t> freeze_spec_constant_ops(const Vector<uint8_t> &p_bytes);

// Convert push-constant variables to storage buffer (read-only) at
// descriptor set 3, binding 120 (the ring-buffer slot used by the
// WebGPU backend).
Vector<uint8_t> convert_push_constants_to_uniforms(const Vector<uint8_t> &p_bytes);

// Split combined image+sampler variables into separate image and sampler
// variables. Rewrites bindings (original binding N becomes sampler=N*2,
// image=N*2+1), inserts new types/variables, and replaces OpLoad of
// combined vars with separate loads + OpSampledImage.
Vector<uint8_t> split_combined_samplers(const Vector<uint8_t> &p_bytes);

// Negate the Y component of gl_Position in vertex shaders.
// Compensates for the difference between Vulkan's Y-down NDC (which
// Godot's GLSL shaders target) and WebGPU's Y-up NDC. Without this, all
// rendered content appears flipped vertically. WGSL has no coordinate-space
// option, so the flip is done in SPIR-V.
Vector<uint8_t> negate_position_y(const Vector<uint8_t> &p_bytes);

// Turn the BuiltIn PointCoord input into a Private variable. WGSL has no point
// coordinate builtin and the WGSL backend rejects it. The renderers emulate
// point size with quads when SUPPORTS_POINT_SIZE is false, so gl_PointCoord
// only remains in branches that never run.
Vector<uint8_t> privatize_point_coord(const Vector<uint8_t> &p_bytes);

// Replace OpMemoryBarrier with OpNop. WGSL has no equivalent; OpControlBarrier
// still lowers to workgroupBarrier()/storageBarrier() and covers synchronization.
Vector<uint8_t> strip_memory_barrier(const Vector<uint8_t> &p_bytes);

// Replace OpIsNan and OpIsInf (from GLSL isnan()/isinf()) with explicit
// comparisons: isnan(x) becomes !(x == x) and isinf(x) becomes
// x > FLT_MAX || x < -FLT_MAX, for 32-bit float scalars and vectors.
Vector<uint8_t> rewrite_is_inf_nan(const Vector<uint8_t> &p_bytes);

// Replace non-finite (infinity, NaN) float constants with FLT_MAX/MIN.
// WGSL forbids non-finite literals in constant expressions; the WGSL backend's
// spvNonFinite() helper is a function call and is invalid at module scope.
Vector<uint8_t> fix_nonfinite_literals(const Vector<uint8_t> &p_bytes);

// Unwrap arrays of handle types (images, samplers, sampled images)
// into single variables. WGSL does not support arrays of handle types and
// SPIRV-Cross rejects them. Rewrites pointer types, removes access chains,
// and updates loads.
Vector<uint8_t> flatten_binding_arrays(const Vector<uint8_t> &p_bytes);

// Infer read-only storage buffers by analyzing write operations.
// Adds OpDecorate NonWritable to StorageBuffer variables that are never
// written to (no OpStore, OpAtomicStore, OpCopyMemory, etc.). This lets the
// WGSL backend emit var<storage, read> instead of var<storage, read_write>.
Vector<uint8_t> infer_readonly_storage(const Vector<uint8_t> &p_bytes);

// Strip OpDecorate NonReadable from StorageBuffer-class variables (leaves
// it untouched on images/textures, where WGSL's write-only storage texture
// mode is valid).
//
// GLSL's `writeonly buffer` qualifier (used e.g. by skeleton.glsl's
// dst_vertices and particles_copy.glsl's Transforms output buffers) makes
// glslang emit NonReadable on the SPIR-V variable. WGSL storage buffers only
// support `read` or `read_write`, never a write-only access mode (unlike
// storage textures), so drop the decoration and let the buffer be emitted as
// read_write. That is semantically equivalent from the shader's perspective
// (it never reads from them anyway).
Vector<uint8_t> strip_writeonly_storage_decoration(const Vector<uint8_t> &p_bytes);

// Move the constant first stored to a function-scope array variable into the
// variable's initializer, when that store is the variable's first use and
// sits in the function's entry block. This lets the backend write
// `var a = array(...)` instead of `var a : array<...>;` plus a later
// `a = array(...)`; Firefox (wgpu, D3D12) on Intel GPUs reads the latter's
// dynamically indexed elements wrong (Godot's canvas quads collapse).
Vector<uint8_t> initialize_local_arrays(const Vector<uint8_t> &p_bytes);

// True when the module reads gl_ViewIndex. WebGPU has no multiview, and the
// WGSL backend rejects that builtin instead of reporting it as unsupported.
bool uses_view_index(const Vector<uint8_t> &p_bytes);

// Run every pass above, in order. Specialization constants are frozen to their
// defaults; specialized variants patch the SPIR-V and translate again.
Vector<uint8_t> prepare_for_wgsl(const Vector<uint8_t> &p_bytes);

} // namespace spirv_preprocess
