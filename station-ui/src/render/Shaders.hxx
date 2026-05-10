#pragma once

#include <bgfx/embedded_shader.h>

#pragma region ShaderIncludes
#pragma region BlitShader
#ifdef WIN32
#include <dx11/vs_blit.sc.bin.h>
#include <dx11/fs_blit.sc.bin.h>
#include <dx10/vs_blit.sc.bin.h>
#include <dx10/fs_blit.sc.bin.h>
#endif
#include <essl/fs_blit.sc.bin.h>
#include <essl/vs_blit.sc.bin.h>
#include <glsl/fs_blit.sc.bin.h>
#include <glsl/vs_blit.sc.bin.h>

#ifdef __APPLE__
#include <metal/fs_blit.sc.bin.h>
#include <metal/vs_blit.sc.bin.h>
#endif
#include <spirv/fs_blit.sc.bin.h>
#include <spirv/vs_blit.sc.bin.h>
#pragma endregion BlitShader
#pragma region BlurShader
#ifdef WIN32
#include <dx11/fs_blur.sc.bin.h>
#include <dx10/fs_blur.sc.bin.h>
#endif
#include <essl/fs_blur.sc.bin.h>
#include <glsl/fs_blur.sc.bin.h>

#ifdef __APPLE__
#include <metal/fs_blur.sc.bin.h>
#endif
#include <spirv/fs_blur.sc.bin.h>
#pragma endregion BlurShader
#pragma region CircleShader
#ifdef WIN32
#include <dx11/vs_circle.sc.bin.h>
#include <dx11/fs_circle.sc.bin.h>
#include <dx11/fs_rounded_rect.sc.bin.h>
#include <dx10/vs_circle.sc.bin.h>
#include <dx10/fs_circle.sc.bin.h>
#include <dx10/fs_rounded_rect.sc.bin.h>
#endif
#include <essl/fs_circle.sc.bin.h>
#include <essl/fs_rounded_rect.sc.bin.h>
#include <essl/vs_circle.sc.bin.h>
#include <glsl/fs_circle.sc.bin.h>
#include <glsl/fs_rounded_rect.sc.bin.h>
#include <glsl/vs_circle.sc.bin.h>
#ifdef __APPLE__
#include <metal/fs_circle.sc.bin.h>
#include <metal/fs_rounded_rect.sc.bin.h>
#include <metal/vs_circle.sc.bin.h>
#endif
#include <spirv/fs_circle.sc.bin.h>
#include <spirv/fs_rounded_rect.sc.bin.h>
#include <spirv/vs_circle.sc.bin.h>
#pragma endregion CircleShader
#pragma region FontShader
#ifdef WIN32
#include <dx11/vs_font.sc.bin.h>
#include <dx11/fs_font.sc.bin.h>
#include <dx10/vs_font.sc.bin.h>
#include <dx10/fs_font.sc.bin.h>
#endif
#include <essl/fs_font.sc.bin.h>
#include <essl/vs_font.sc.bin.h>
#include <glsl/fs_font.sc.bin.h>
#include <glsl/vs_font.sc.bin.h>
#ifdef __APPLE__
#include <metal/fs_font.sc.bin.h>
#include <metal/vs_font.sc.bin.h>
#endif
#include <spirv/fs_font.sc.bin.h>
#include <spirv/vs_font.sc.bin.h>
#pragma endregion FontShader
#pragma region PolyShader
#ifdef WIN32
#include <dx11/vs_poly.sc.bin.h>
#include <dx11/fs_poly.sc.bin.h>
#include <dx10/vs_poly.sc.bin.h>
#include <dx10/fs_poly.sc.bin.h>
#endif
#include <essl/fs_poly.sc.bin.h>
#include <essl/vs_poly.sc.bin.h>
#include <glsl/fs_poly.sc.bin.h>
#include <glsl/vs_poly.sc.bin.h>

#ifdef __APPLE__
#include <metal/fs_poly.sc.bin.h>
#include <metal/vs_poly.sc.bin.h>
#endif
#include <spirv/fs_poly.sc.bin.h>
#include <spirv/vs_poly.sc.bin.h>
#pragma endregion PolyShader
#pragma region TunnelShader
#ifdef WIN32
#include <dx11/fs_tunnel.sc.bin.h>
#include <dx10/fs_tunnel.sc.bin.h>
#endif
#include <essl/fs_tunnel.sc.bin.h>
#include <glsl/fs_tunnel.sc.bin.h>

#ifdef __APPLE__
#include <metal/fs_tunnel.sc.bin.h>
#endif
#include <spirv/fs_tunnel.sc.bin.h>
#pragma endregion TunnelShader
#pragma region MengerShader
#ifdef WIN32
#include <dx11/fs_menger.sc.bin.h>
#include <dx10/fs_menger.sc.bin.h>
#endif
#include <essl/fs_menger.sc.bin.h>
#include <glsl/fs_menger.sc.bin.h>

#ifdef __APPLE__
#include <metal/fs_menger.sc.bin.h>
#endif
#include <spirv/fs_menger.sc.bin.h>
#pragma endregion MengerShader
#pragma region FractalShader
#ifdef WIN32
#include <dx11/fs_fractal.sc.bin.h>
#include <dx10/fs_fractal.sc.bin.h>
#endif
#include <essl/fs_fractal.sc.bin.h>
#include <glsl/fs_fractal.sc.bin.h>

#ifdef __APPLE__
#include <metal/fs_fractal.sc.bin.h>
#endif
#include <spirv/fs_fractal.sc.bin.h>
#pragma endregion FractalShader
#pragma endregion
