# Ray queries need shader model 6.5, which only DXC compiles. Shaders become headers at build time.
find_program(BLACKOUT_DXC NAMES dxc dxc.exe
    HINTS ENV DXC_ROOT "${CMAKE_SOURCE_DIR}/out/toolchain/dxc"
    PATH_SUFFIXES bin NO_CMAKE_FIND_ROOT_PATH)
if(NOT BLACKOUT_DXC)
    message(FATAL_ERROR "blackout-rt needs the DirectX Shader Compiler (https://github.com/microsoft/DirectXShaderCompiler/releases): pass -DBLACKOUT_DXC=/path/to/dxc")
endif()

function(rt_add_shader target source entry profile symbol)
    cmake_parse_arguments(PARSE_ARGV 5 shader "" "HEADER" "")
    if(NOT shader_HEADER)
        set(shader_HEADER ${symbol})
    endif()
    set(output "${CMAKE_CURRENT_BINARY_DIR}/shaders/${shader_HEADER}.h")
    file(GLOB includes CONFIGURE_DEPENDS "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../shaders/*.hlsli")
    add_custom_command(OUTPUT "${output}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/shaders"
        COMMAND "${BLACKOUT_DXC}" -nologo -T ${profile} -E ${entry} -HV 2021 -O3 -WX -Fh "${output}" -Vn ${symbol} "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../shaders/${source}"
        DEPENDS "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../shaders/${source}" ${includes}
        VERBATIM)
    target_sources(${target} PRIVATE "${output}")
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/shaders")
endfunction()

# Every pass of the mod: the module and its test build the same set.
function(rt_add_shaders target)
    rt_add_shader(${target} DebugView.hlsl vertex vs_6_5 DebugViewVertex)
    rt_add_shader(${target} DebugView.hlsl pixel ps_6_5 DebugViewPixel)
    rt_add_shader(${target} DebugView.hlsl pixelMultisampled ps_6_5 DebugViewPixelMultisampled)
    foreach(pass Guides Occlusion Refine Temporal Variance Wavelet)
        rt_add_shader(${target} ${pass}.hlsl main cs_6_5 ${pass}Shader HEADER ${pass})
    endforeach()
    rt_add_shader(${target} Composite.hlsl vertex vs_6_5 CompositeVertex)
    rt_add_shader(${target} Composite.hlsl pixel ps_6_5 CompositePixel)
endfunction()
