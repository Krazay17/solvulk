#include "render.h"
#include "webgpu/webgpu.h"

int Sol_Render_GPU_Init(void *hwnd, void *hInstance)
{
    WGPUInstance instance = wgpuCreateInstance(&WGPU_INSTANCE_DESCRIPTOR_INIT);
    WGPUFuture future     = wgpuInstanceRequestAdapter(instance, &WGPU_REQUEST_ADAPTER_OPTIONS_INIT,
                                                       WGPU_REQUEST_ADAPTER_CALLBACK_INFO_INIT);
}