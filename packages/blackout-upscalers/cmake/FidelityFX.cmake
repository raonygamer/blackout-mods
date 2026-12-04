# AMD's FSR SDK 2.4.0: the signed upscaler and frame generation libraries and the headers to call them, all of which AMD's
# licence file lists as MIT. Fetched at configure time and checked against these hashes.
set(UPSCALERS_FFX_REVISION 7539ae8b6568ad29ed78a753404351daf3b5cca7)
set(UPSCALERS_FFX "${CMAKE_CURRENT_BINARY_DIR}/fidelityfx")

function(upscalers_fetch path hash)
    file(DOWNLOAD "https://raw.githubusercontent.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK/${UPSCALERS_FFX_REVISION}/Kits/FidelityFX/${path}"
        "${UPSCALERS_FFX}/${path}" EXPECTED_HASH "SHA256=${hash}" TLS_VERIFY ON STATUS status)
    list(GET status 0 code)
    if(NOT code EQUAL 0)
        message(FATAL_ERROR "Could not fetch ${path}: ${status}")
    endif()
endfunction()

upscalers_fetch(api/include/ffx_api.h 4d9dcf243ef5efbf03340a02f16b51a22053243a22e8a9a0b3ce91c26982b4bf)
upscalers_fetch(api/include/ffx_api_types.h 53f07c113a9ba493f297656e4481b6539aed0afc9f3cc8da682aa477d270c46c)
upscalers_fetch(api/include/dx12/ffx_api_dx12.h c9afbc3c4c673723e9e5369a666f0ff54560543b5a93537f8ff453bf1c3bf530)
upscalers_fetch(upscalers/include/ffx_upscale.h 13091e7fe5fd9c82b1fb7c044b9f08f664d9653f599d2ea500738709236fca4d)
upscalers_fetch(framegeneration/include/ffx_framegeneration.h bc78a18aa95f5157b4699b0602700592b624788c5bc55d1762cb46a1b6557ca1)
upscalers_fetch(framegeneration/include/ffx_framegeneration_api_types.h 396596af3df63310674e8036abd2ad0fcd061e61334e7a2c76653a2be3c686b4)
upscalers_fetch(framegeneration/include/dx12/ffx_api_framegeneration_dx12.h 8ddb1cb78f83caf3598509df4968e84c851504cd6c00d9923261a5fc2c7ef0ed)
upscalers_fetch(docs/license.md 32357259b965d6a8001e9e508ba60eda6034027c5923a7d226ffbaff813c2bfb)
upscalers_fetch(signedbin/amd_fidelityfx_loader_dx12.dll e2191d3c0828be45eb8affd4e3ec0378f2293adc345b772a7170edcf3b021ecb)
upscalers_fetch(signedbin/amd_fidelityfx_upscaler_dx12.dll aad4fccccb29084a655f9a4f9f613bd22c8c03fb4a0f8840148cc6543b4ccace)
upscalers_fetch(signedbin/amd_fidelityfx_framegeneration_dx12.dll e6843252f58b0341a0d80f6a20bc0d840643ee95bc48c22cac08745344577bb6)

# the package's assets: the libraries beside the module and AMD's licence
set(UPSCALERS_ASSETS "${CMAKE_CURRENT_BINARY_DIR}/package-assets")
foreach(library amd_fidelityfx_loader_dx12.dll amd_fidelityfx_upscaler_dx12.dll amd_fidelityfx_framegeneration_dx12.dll)
    configure_file("${UPSCALERS_FFX}/signedbin/${library}" "${UPSCALERS_ASSETS}/fidelityfx/${library}" COPYONLY)
endforeach()
configure_file("${UPSCALERS_FFX}/docs/license.md" "${UPSCALERS_ASSETS}/fidelityfx/AMD-FidelityFX-license.md" COPYONLY)
