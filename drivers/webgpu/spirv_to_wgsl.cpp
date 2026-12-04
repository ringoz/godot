/**************************************************************************/
/*  spirv_to_wgsl.cpp                                                     */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/

#include "spirv_to_wgsl.h"

#include "spirv_cross_wrapper.h"
#include "spirv_preprocess.h"

#include <cstdlib>
#include <cstring>
#include <vector>

char *webgpu_spirv_to_wgsl(const uint8_t *p_spv, int p_size, String *r_error) {
	if (p_size < 20 || (p_size % 4) != 0) {
		if (r_error) {
			*r_error = "invalid SPIR-V size";
		}
		return nullptr;
	}

	Vector<uint8_t> input;
	input.resize(p_size);
	memcpy(input.ptrw(), p_spv, p_size);

	if (spirv_preprocess::uses_view_index(input)) {
		if (r_error) {
			*r_error = "multiview (gl_ViewIndex) is not supported by WebGPU";
		}
		return nullptr;
	}

	// WGSL has no module-level specialization constants, so always bake their
	// default values here. Pipeline variants carry patched defaults in the
	// SPIR-V (see _patch_spirv_spec_constants), so each variant gets its own
	// translation — cached by the patched SPIR-V hash.
	const Vector<uint8_t> spv = spirv_preprocess::prepare_for_wgsl(input);
	std::vector<uint32_t> words(spv.size() / 4);
	memcpy(words.data(), spv.ptr(), spv.size());

	char *error_msg = nullptr;
	char *out = spirv_cross_wgsl_translate(words.data(), words.size(), &error_msg);
	if (out == nullptr && r_error) {
		*r_error = error_msg ? String::utf8(error_msg) : String("unknown error");
	}
	if (error_msg) {
		free(error_msg);
	}
	return out;
}
