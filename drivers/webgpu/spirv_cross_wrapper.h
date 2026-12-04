/**************************************************************************/
/*  spirv_cross_wrapper.h                                                 */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/

#pragma once

#include <cstddef>
#include <cstdint>

// Translates SPIR-V to WGSL with SPIRV-Cross' WGSL backend.
//
// This is the only place that includes SPIRV-Cross headers: the thirdparty
// library is compiled with exceptions enabled, while the rest of the driver is
// built with Godot's -fno-exceptions.
//
// On success: returns a malloc'd null-terminated string (caller must free).
// On failure: returns nullptr and writes a malloc'd error message to *r_error
//             (also malloc'd, caller must free).
char *spirv_cross_wgsl_translate(const uint32_t *p_words, size_t p_word_count, char **r_error);
