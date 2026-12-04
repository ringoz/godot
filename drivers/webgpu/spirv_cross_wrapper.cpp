/**************************************************************************/
/*  spirv_cross_wrapper.cpp                                               */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/

#include "spirv_cross_wrapper.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <string>

#include <spirv_wgsl.hpp>

static char *malloc_string(const char *p_text, size_t p_length) {
	char *out = (char *)malloc(p_length + 1);
	if (out) {
		memcpy(out, p_text, p_length);
		out[p_length] = '\0';
	}
	return out;
}

char *spirv_cross_wgsl_translate(const uint32_t *p_words, size_t p_word_count, char **r_error) {
	try {
		SPIRV_CROSS_NAMESPACE::CompilerWGSL compiler(p_words, p_word_count);

		SPIRV_CROSS_NAMESPACE::CompilerWGSL::Options options;
		// spirv_preprocess has already split combined image samplers and
		// assigned their bindings, so the backend must not reassign them.
		options.resolve_binding_conflicts = false;
		options.combined_sampler_binding_offset = 0;
		// Godot shaders sample in non-uniform control flow; WGSL rejects
		// implicit derivatives there unless the diagnostic is disabled.
		options.allow_non_uniform_derivatives = true;
		compiler.set_wgsl_options(options);

		std::string wgsl = compiler.compile();

		for (const SPIRV_CROSS_NAMESPACE::CompilerWGSL::Warning &warning : compiler.get_warnings()) {
			fprintf(stderr, "WebGPU: WGSL translation warning (%s): %s\n",
					SPIRV_CROSS_NAMESPACE::CompilerWGSL::get_warning_name(warning.kind),
					warning.message.c_str());
		}

		return malloc_string(wgsl.c_str(), wgsl.size());
	} catch (const std::exception &e) {
		if (r_error) {
			*r_error = malloc_string(e.what(), strlen(e.what()));
		}
		return nullptr;
	} catch (...) {
		if (r_error) {
			static const char msg[] = "unknown SPIRV-Cross error";
			*r_error = malloc_string(msg, sizeof(msg) - 1);
		}
		return nullptr;
	}
}
