def can_build(env, platform):
    # glslang is needed by every RenderingDevice backend (Vulkan, Direct3D 12,
    # Metal, WebGPU) to compile GDShader source to SPIR-V. OpenGL doesn't use it.
    return env["vulkan"] or env["d3d12"] or env["metal"] or env["webgpu"]


def configure(env):
    pass
