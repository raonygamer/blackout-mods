# The inference engine linked into mod.dll: ncnn and Real-ESRGAN-ncnn-vulkan from the submodule, unmodified, and
# bc7enc for the cache. Sets upscaler_assets and upscaler_asset_files to the models and licences the package carries.
enable_language(C)
include(FetchContent)
set(esrgan "${CMAKE_CURRENT_SOURCE_DIR}/third_party/Real-ESRGAN-ncnn-vulkan")
if(NOT EXISTS "${esrgan}/src/ncnn/CMakeLists.txt" OR NOT EXISTS "${esrgan}/src/ncnn/glslang/CMakeLists.txt")
    message(FATAL_ERROR "The Real-ESRGAN submodule is incomplete. From the repository root run:\n"
        "  git submodule update --init packages/blackout-texture-upscaler/third_party/Real-ESRGAN-ncnn-vulkan\n"
        "  git -C packages/blackout-texture-upscaler/third_party/Real-ESRGAN-ncnn-vulkan -c url.https://github.com/.insteadOf=git@github.com: submodule update --init src/ncnn\n"
        "  git -C packages/blackout-texture-upscaler/third_party/Real-ESRGAN-ncnn-vulkan/src/ncnn -c url.https://github.com/.insteadOf=git@github.com: submodule update --init glslang")
endif()

FetchContent_Declare(vulkan_headers GIT_REPOSITORY https://github.com/KhronosGroup/Vulkan-Headers.git
                     GIT_TAG 29f979ee5aa58b7b005f805ea8df7a855c39ff37 SOURCE_SUBDIR none)
FetchContent_Declare(bc7enc GIT_REPOSITORY https://github.com/richgel999/bc7enc.git
                     GIT_TAG f66c2e489b07138f2673a2fb3d27c1aa1d565c48 SOURCE_SUBDIR none)
FetchContent_Declare(esrgan_models
    URL https://github.com/xinntao/Real-ESRGAN/releases/download/v0.2.5.0/realesrgan-ncnn-vulkan-20220424-ubuntu.zip
    URL_HASH SHA256=e5aa6eb131234b87c0c51f82b89390f5e3e642b7b70f2b9bbe95b6a285a40c96
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE SOURCE_SUBDIR none)
FetchContent_MakeAvailable(vulkan_headers bc7enc esrgan_models)
set(models_license "${CMAKE_CURRENT_BINARY_DIR}/downloads/Real-ESRGAN-LICENSE.txt")
file(DOWNLOAD https://raw.githubusercontent.com/xinntao/Real-ESRGAN/v0.3.0/LICENSE "${models_license}"
     EXPECTED_HASH SHA256=4a699ec4863d96a91fc265948a0c90033f7e8735d515524dcf3444736406e0c2)

# The Vulkan loader's import library. A Windows host takes it from the Vulkan SDK; a cross build makes one from the
# headers, since only the names of the loader's exports are needed.
if(CMAKE_HOST_WIN32)
    find_library(vulkan_loader NAMES vulkan-1 HINTS "$ENV{VULKAN_SDK}/Lib" REQUIRED)
else()
    find_program(dlltool NAMES llvm-dlltool REQUIRED)
    set(vulkan_loader "${CMAKE_CURRENT_BINARY_DIR}/vulkan-1.lib")
    execute_process(COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_LIST_DIR}/vulkan_exports.py"
        "${vulkan_headers_SOURCE_DIR}/include/vulkan/vulkan_core.h" "${CMAKE_CURRENT_BINARY_DIR}/vulkan-1.def" COMMAND_ERROR_IS_FATAL ANY)
    execute_process(COMMAND "${dlltool}" -m i386:x86-64 -d "${CMAKE_CURRENT_BINARY_DIR}/vulkan-1.def" -l "${vulkan_loader}" COMMAND_ERROR_IS_FATAL ANY)
endif()

# ncnn, configured as upstream's own build does, without OpenMP: tiles run on the GPU
function(upscaler_add_ncnn)
    set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
    set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
    set(CMAKE_WARN_DEPRECATED OFF)
    set(Vulkan_INCLUDE_DIR "${vulkan_headers_SOURCE_DIR}/include" CACHE PATH "" FORCE)
    set(Vulkan_LIBRARY "${vulkan_loader}" CACHE FILEPATH "" FORCE)
    foreach(option NCNN_VULKAN NCNN_VULKAN_ONLINE_SPIRV)
        set(${option} ON)
    endforeach()
    foreach(option NCNN_INSTALL_SDK NCNN_PIXEL_ROTATE NCNN_PIXEL_AFFINE NCNN_PIXEL_DRAWING NCNN_BUILD_BENCHMARK NCNN_BUILD_TESTS NCNN_BUILD_TOOLS
            NCNN_BUILD_EXAMPLES NCNN_OPENMP NCNN_PYTHON NCNN_C_API NCNN_DISABLE_RTTI NCNN_DISABLE_EXCEPTION NCNN_RUNTIME_CPU NCNN_AVX2 NCNN_AVX NCNN_FMA
            NCNN_F16C NCNN_XOP NCNN_AVX512 NCNN_AVXVNNI ENABLE_GLSLANG_BINARIES ENABLE_HLSL ENABLE_CTEST BUILD_TESTING)
        set(${option} OFF)
    endforeach()
    set(SKIP_GLSLANG_INSTALL ON)
    # the layers the Real-ESRGAN networks use
    set(layers absval argmax batchnorm bias bnll concat convolution crop deconvolution dropout eltwise elu embed exp flatten innerproduct input log lrn
        memorydata mvn pooling power prelu proposal reduction relu reshape roipooling scale sigmoid slice softmax split spp tanh threshold binaryop unaryop
        convolutiondepthwise padding squeezenet expanddims normalize permute priorbox detectionoutput interp deconvolutiondepthwise shufflechannel
        instancenorm clip reorg yolodetectionoutput quantize dequantize yolov3detectionoutput psroipooling roialign packing requantize cast hardsigmoid
        selu hardswish noop pixelshuffle deepcopy mish statisticspooling swish gemm groupnorm layernorm softplus)
    set(used concat convolution crop eltwise flatten innerproduct input prelu relu split binaryop padding interp packing cast pixelshuffle)
    foreach(layer IN LISTS layers)
        if(layer IN_LIST used)
            set(WITH_LAYER_${layer} ON)
        else()
            set(WITH_LAYER_${layer} OFF)
        endif()
    endforeach()
    add_subdirectory("${esrgan}/src/ncnn" "${CMAKE_CURRENT_BINARY_DIR}/ncnn" EXCLUDE_FROM_ALL SYSTEM)
endfunction()
upscaler_add_ncnn()
# ncnn takes both <intrin.h> and <cpuid.h> from clang, whose macro then hides the intrinsic it calls under _MSC_VER;
# keeping <cpuid.h> out leaves the Microsoft one
if(MSVC AND CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    target_compile_definitions(ncnn PRIVATE __CPUID_H)
endif()

find_program(glslang_validator NAMES glslangValidator HINTS "$ENV{VULKAN_SDK}/bin" "$ENV{VULKAN_SDK}/Bin" NO_CMAKE_FIND_ROOT_PATH REQUIRED)
set(shader_directory "${CMAKE_CURRENT_BINARY_DIR}/shaders")
file(MAKE_DIRECTORY "${shader_directory}")
set(shader_headers)
foreach(shader realesrgan_preproc realesrgan_postproc realesrgan_preproc_tta realesrgan_postproc_tta)
    foreach(variant "" _fp16s _int8s)
        set(definitions)
        if(variant STREQUAL _fp16s)
            set(definitions -DNCNN_fp16_storage=1)
        elseif(variant STREQUAL _int8s)
            set(definitions -DNCNN_fp16_storage=1 -DNCNN_int8_storage=1)
        endif()
        set(header "${shader_directory}/${shader}${variant}.spv.hex.h")
        add_custom_command(OUTPUT "${header}"
            COMMAND "${glslang_validator}" ${definitions} -V -s -x -o "${header}" "${esrgan}/src/${shader}.comp"
            DEPENDS "${esrgan}/src/${shader}.comp" VERBATIM)
        list(APPEND shader_headers "${header}")
    endforeach()
endforeach()

add_library(upscaler-engine STATIC "${esrgan}/src/realesrgan.cpp" "${bc7enc_SOURCE_DIR}/bc7enc.c" ${shader_headers})
target_include_directories(upscaler-engine SYSTEM PUBLIC "${esrgan}/src" "${bc7enc_SOURCE_DIR}")
target_include_directories(upscaler-engine PRIVATE "${shader_directory}")
target_compile_options(upscaler-engine PRIVATE -w)
target_link_libraries(upscaler-engine PUBLIC ncnn)

# a machine without Vulkan still loads the mod, which then says so
function(upscaler_delay_vulkan module)
    target_link_options(${module} PRIVATE /DELAYLOAD:vulkan-1.dll)
    target_link_libraries(${module} PRIVATE delayimp)
endfunction()

# the package's models and every licence of what is built into it
set(upscaler_assets "${CMAKE_CURRENT_BINARY_DIR}/payload/assets")
set(upscaler_asset_files)
function(upscaler_asset source name)
    configure_file("${source}" "${upscaler_assets}/${name}" COPYONLY)
    set(upscaler_asset_files ${upscaler_asset_files} "${name}" PARENT_SCOPE)
endfunction()
foreach(model realesrgan-x4plus realesrgan-x4plus-anime realesr-animevideov3-x2 realesr-animevideov3-x3 realesr-animevideov3-x4)
    foreach(extension param bin)
        upscaler_asset("${esrgan_models_SOURCE_DIR}/models/${model}.${extension}" "models/${model}.${extension}")
    endforeach()
endforeach()
upscaler_asset("${models_license}" licenses/Real-ESRGAN-models.txt)
upscaler_asset("${esrgan}/LICENSE" licenses/Real-ESRGAN-ncnn-vulkan.txt)
upscaler_asset("${esrgan}/src/ncnn/LICENSE.txt" licenses/ncnn.txt)
upscaler_asset("${esrgan}/src/ncnn/glslang/LICENSE.txt" licenses/glslang.txt)
upscaler_asset("${vulkan_headers_SOURCE_DIR}/LICENSE.md" licenses/Vulkan-Headers.txt)
upscaler_asset("${bc7enc_SOURCE_DIR}/LICENSE" licenses/bc7enc.txt)
