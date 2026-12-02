/*
 * File: vkrender.c
 * Author: Josh Massarella
 * GitHub: https://github.com/Krazay17
 * Created: 2026-07-04
 *
 */

#include "vkrender.h"
#include "sol_core.h"
#include "sol_math.h"
#include "platform.h"
#include "model.h"
#include "image.h"

typedef struct
{
    VkBuffer vertexBuffer;
    VkDeviceMemory vertexMemory;
    VkBuffer indexBuffer;
    VkDeviceMemory indexMemory;
    uint32_t indexCount;
    SolMaterial material;
} SolGpuMesh;

typedef struct
{
    SolGpuMesh *meshes;
    u32 mesh_count;
} SolGpuModel;

static SolVkState solvkstate = {0};

static u32 boundPipeline;

static SolGpuImage gpuImages[1024];
static SolGpuModel gpuModels[MODELKIND_COUNT];

static SolPipe pipes[PIPE_COUNT];

static ScBufferDescriptor descriptors[DESC_COUNT];
static SolImageDescriptor image_array_descriptor;

static SolFrameBuffer frameBuffers[FRAMEBUFFER_COUNT];

static SolImageUploadConfig image_upload[SOL_TEXTURE_COUNT] = {
    [SOL_TEXTURE_REDSKY] = {.Uwrap = VK_SAMPLER_ADDRESS_MODE_REPEAT},
};

static SolFrameBufferConfig buffer_config[FRAMEBUFFER_COUNT] = {
    [FRAMEBUFFER_VERT] =
        {
            .size  = sizeof(RenderVert) * MAX_BUFFER_VERTS,
            .stage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
        },
};

static SolPipelineConfig pipe_config[PIPE_COUNT] = {
    [PIPE_SKYBOX] =
        {
            .vertResource      = "skybox.vert.spv",
            .fragResource      = "coral_reef.frag.spv",
            .depthTest         = 1,
            .depthWrite        = 0,
            .blendMode         = BLEND_NONE,
            .depthCompareOp    = VK_COMPARE_OP_LESS_OR_EQUAL,
            .cullMode          = VK_CULL_MODE_NONE,
            .primitiveTopology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
            .descId            = {DESC_SCENE_UBO, DESC_IMAGES, DESC_GAME_UBO},
            .descCount         = 3,
        },
    [PIPE_MODEL] =
        {
            .vertResource      = "model.vert.spv",
            .fragResource      = "model.frag.spv",
            .depthTest         = 1,
            .depthWrite        = 1,
            .blendMode         = BLEND_ALPHA,
            .cullMode          = VK_CULL_MODE_NONE,
            .pushRangeSize     = sizeof(SolMaterial),
            .pushStageFlags    = VK_SHADER_STAGE_FRAGMENT_BIT,
            .primitiveTopology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
            .type              = VERTEX_TRI,
            .descId            = {DESC_GAME_UBO, DESC_SCENE_UBO, DESC_MODEL_SSBO, DESC_ORTHO_UBO, DESC_IMAGES},
            .descCount         = 5,
        },
    [PIPE_MODEL_TRANSPARENT] =
        {
            .vertResource      = "model.vert.spv",
            .fragResource      = "model.frag.spv",
            .depthTest         = 1,
            .depthWrite        = 0,
            .blendMode         = BLEND_ALPHA,
            .cullMode          = VK_CULL_MODE_NONE,
            .pushRangeSize     = sizeof(SolMaterial),
            .pushStageFlags    = VK_SHADER_STAGE_FRAGMENT_BIT,
            .primitiveTopology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
            .type              = VERTEX_TRI,
            .descId            = {DESC_GAME_UBO, DESC_SCENE_UBO, DESC_MODEL_SSBO, DESC_ORTHO_UBO, DESC_IMAGES},
            .descCount         = 5,
        },
    [PIPE_MODEL_SKINNED] =
        {
            .vertResource      = "model_skinned.vert.spv",
            .fragResource      = "model.frag.spv",
            .type              = VERTEX_SKINNED,
            .depthTest         = 1,
            .depthWrite        = 1,
            .blendMode         = BLEND_ALPHA,
            .cullMode          = VK_CULL_MODE_NONE,
            .pushRangeSize     = sizeof(SolMaterial),
            .pushStageFlags    = VK_SHADER_STAGE_FRAGMENT_BIT,
            .primitiveTopology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
            .descId = {DESC_GAME_UBO, DESC_SCENE_UBO, DESC_MODEL_SSBO, DESC_ORTHO_UBO, DESC_IMAGES, DESC_SKINNING_SSBO},
            .descCount = 6,
        },
    [PIPE_TEXT] =
        {
            .vertResource      = "text2d.vert.spv",
            .fragResource      = "text2d.frag.spv",
            .blendMode         = BLEND_ALPHA,
            .cullMode          = VK_CULL_MODE_NONE,
            .primitiveTopology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
            .descId            = {DESC_ORTHO_UBO, DESC_FONT_SSBO, DESC_IMAGES},
            .descCount         = 3,
        },
    [PIPE_RECT] =
        {
            .vertResource      = "rect.vert.spv",
            .fragResource      = "rect.frag.spv",
            .blendMode         = BLEND_ALPHA,
            .cullMode          = VK_CULL_MODE_NONE,
            .primitiveTopology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
            .descId            = {DESC_ORTHO_UBO, DESC_RECT_SSBO, DESC_IMAGES},
            .descCount         = 3,
        },
    [PIPE_TEXT_3D] =
        {
            .vertResource      = "quad.vert.spv",
            .fragResource      = "text3d.frag.spv",
            .depthTest         = 1,
            .depthWrite        = 1,
            .blendMode         = BLEND_ALPHA,
            .cullMode          = VK_CULL_MODE_NONE,
            .primitiveTopology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
            .descId            = {DESC_GAME_UBO, DESC_SCENE_UBO, DESC_QUAD_SSBO, DESC_IMAGES},
            .descCount         = 4,
        },
    [PIPE_TEXT_3D_FRONT] =
        {
            .vertResource      = "quad.vert.spv",
            .fragResource      = "text3d.frag.spv",
            .depthTest         = 0,
            .depthWrite        = 0,
            .blendMode         = BLEND_ALPHA,
            .cullMode          = VK_CULL_MODE_NONE,
            .primitiveTopology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
            .descId            = {DESC_GAME_UBO, DESC_SCENE_UBO, DESC_QUAD_SSBO, DESC_IMAGES},
            .descCount         = 4,
        },
    [PIPE_SPHERE] =
        {
            .vertResource      = "sphere.vert.spv",
            .fragResource      = "sphere.frag.spv",
            .depthTest         = 1,
            .depthWrite        = 1,
            .blendMode         = BLEND_ALPHA,
            .cullMode          = VK_CULL_MODE_BACK_BIT,
            .descId            = {DESC_GAME_UBO, DESC_SCENE_UBO, DESC_SPHERE_SSBO},
            .descCount         = 3,
            .primitiveTopology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
        },
    [PIPE_SPHERE_FX] =
        {
            .vertResource      = "sphere.vert.spv",
            .fragResource      = "sphere.frag.spv",
            .depthTest         = 1,
            .depthWrite        = 0,
            .blendMode         = BLEND_ADDITIVE,
            .cullMode          = VK_CULL_MODE_BACK_BIT,
            .descId            = {DESC_GAME_UBO, DESC_SCENE_UBO, DESC_SPHERE_SSBO},
            .descCount         = 3,
            .primitiveTopology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
        },
    [PIPE_FIREBALL] =
        {
            .vertResource      = "sphere.vert.spv",
            .fragResource      = "fireball.frag.spv",
            .depthTest         = 1,
            .depthWrite        = 1,
            .blendMode         = BLEND_ALPHA,
            .cullMode          = VK_CULL_MODE_BACK_BIT,
            .descId            = {DESC_GAME_UBO, DESC_SCENE_UBO, DESC_SPHERE_SSBO},
            .descCount         = 3,
            .primitiveTopology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
        },
    // [PIPE_PLASMA] =
    //     {
    //         .vertResource      = "sphere.vert.spv",
    //         .fragResource      = "plasma2.frag.spv",
    //         .depthTest         = 1,
    //         .depthWrite        = 1,
    //         .blendMode         = BLEND_ALPHA,
    //         .cullMode          = VK_CULL_MODE_BACK_BIT,
    //         .descId            = {DESC_GAME_UBO, DESC_SCENE_UBO, DESC_SPHERE_SSBO},
    //         .descCount         = 3,
    //         .primitiveTopology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
    //     },
    [PIPE_QUAD] =
        {
            .vertResource      = "quad.vert.spv",
            .fragResource      = "sprite.frag.spv",
            .depthTest         = 1,
            .depthWrite        = 0,
            .blendMode         = BLEND_ALPHA,
            .cullMode          = VK_CULL_MODE_NONE,
            .primitiveTopology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
            .descId            = {DESC_GAME_UBO, DESC_SCENE_UBO, DESC_QUAD_SSBO, DESC_IMAGES},
            .descCount         = 4,
        },
    // [PIPE_FRACTAL_PYRAMID] =
    //     {
    //         .vertResource      = "quad.vert.spv",
    //         .fragResource      = "fractal_pyramid.frag.spv",
    //         .depthTest         = 1,
    //         .depthWrite        = 0,
    //         .blendMode         = BLEND_ALPHA,
    //         .cullMode          = VK_CULL_MODE_NONE,
    //         .primitiveTopology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
    //         .descId            = {DESC_GAME_UBO, DESC_SCENE_UBO, DESC_QUAD_SSBO, DESC_IMAGES},
    //         .descCount         = 4,
    //     },
    [PIPE_QUAD_ADD] =
        {
            .vertResource      = "quad.vert.spv",
            .fragResource      = "sprite.frag.spv",
            .depthTest         = 1,
            .depthWrite        = 0,
            .blendMode         = BLEND_ADDITIVE,
            .cullMode          = VK_CULL_MODE_NONE,
            .primitiveTopology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
            .descId            = {DESC_GAME_UBO, DESC_SCENE_UBO, DESC_QUAD_SSBO, DESC_IMAGES},
            .descCount         = 4,
        },
    [PIPE_QUAD_FRONT] =
        {
            .vertResource      = "quad.vert.spv",
            .fragResource      = "sprite.frag.spv",
            .depthTest         = 0,
            .depthWrite        = 0,
            .blendMode         = BLEND_ADDITIVE,
            .cullMode          = VK_CULL_MODE_NONE,
            .primitiveTopology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
            .descId            = {DESC_GAME_UBO, DESC_SCENE_UBO, DESC_QUAD_SSBO, DESC_IMAGES},
            .descCount         = 4,
        },
    [PIPE_RIBBON] =
        {
            .vertResource      = "ribbon.vert.spv",
            .fragResource      = "sprite.frag.spv",
            .depthTest         = 1,
            .depthWrite        = 0,
            .blendMode         = BLEND_ALPHA,
            .cullMode          = VK_CULL_MODE_NONE,
            .primitiveTopology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
            .descId            = {DESC_GAME_UBO, DESC_SCENE_UBO, DESC_RIBBON_SSBO, DESC_IMAGES},
            .descCount         = 4,
        },
    [PIPE_RIBBON_ADD] =
        {
            .vertResource      = "ribbon.vert.spv",
            .fragResource      = "sprite.frag.spv",
            .depthTest         = 1,
            .depthWrite        = 0,
            .blendMode         = BLEND_ADDITIVE,
            .cullMode          = VK_CULL_MODE_NONE,
            .primitiveTopology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
            .descId            = {DESC_GAME_UBO, DESC_SCENE_UBO, DESC_RIBBON_SSBO, DESC_IMAGES},
            .descCount         = 4,
        },
    [PIPE_RIBBON_FRONT] =
        {
            .vertResource      = "ribbon.vert.spv",
            .fragResource      = "sprite.frag.spv",
            .depthTest         = 0,
            .depthWrite        = 0,
            .blendMode         = BLEND_ADDITIVE,
            .cullMode          = VK_CULL_MODE_NONE,
            .primitiveTopology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
            .descId            = {DESC_GAME_UBO, DESC_SCENE_UBO, DESC_RIBBON_SSBO, DESC_IMAGES},
            .descCount         = 4,
        },
    [PIPE_HEALTHBAR] =
        {
            .vertResource      = "quad.vert.spv",
            .fragResource      = "healthbar.frag.spv",
            .depthTest         = 1,
            .depthWrite        = 1,
            .blendMode         = BLEND_ALPHA,
            .cullMode          = VK_CULL_MODE_BACK_BIT,
            .primitiveTopology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
            .descId            = {DESC_GAME_UBO, DESC_SCENE_UBO, DESC_QUAD_SSBO, DESC_IMAGES},
            .descCount         = 4,
        },
    [PIPE_LINE] =
        {
            .vertResource      = "line.vert.spv",
            .fragResource      = "line.frag.spv",
            .depthTest         = 1,
            .depthWrite        = 1,
            .blendMode         = BLEND_ALPHA,
            .cullMode          = VK_CULL_MODE_NONE,
            .pushRangeSize     = 0,
            .pushStageFlags    = 0,
            .type              = VERTEX_POINT,
            .primitiveTopology = VK_PRIMITIVE_TOPOLOGY_LINE_LIST,
            .descId            = {DESC_SCENE_UBO},
            .descCount         = 1,
        },
    // [PIPE_PARTICLE_DRAGON] =
    //     {
    //         .vertResource      = "sphere.vert.spv",
    //         .fragResource      = "particle_dragon.frag.spv",
    //         .depthTest         = 1,
    //         .depthWrite        = 1,
    //         .blendMode         = BLEND_ALPHA,
    //         .cullMode          = VK_CULL_MODE_BACK_BIT,
    //         .descId            = {DESC_GAME_UBO, DESC_SCENE_UBO, DESC_SPHERE_SSBO},
    //         .descCount         = 3,
    //         .primitiveTopology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
    //     },

};

static SolDescriptorConfig desc_config[DESC_COUNT] = {
    [DESC_GAME_UBO]      = {.kind       = DESC_KIND_BUFFER,
                            .stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                            .as.buffer =
                                {
                                    .size = sizeof(GameUtilUBO),
                                    .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                                }},
    [DESC_ORTHO_UBO]     = {.kind       = DESC_KIND_BUFFER,
                            .stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
                            .as.buffer =
                                {
                                    .size = sizeof(OrthoUBO),
                                    .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                                }},
    [DESC_SCENE_UBO]     = {.kind       = DESC_KIND_BUFFER,
                            .stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                            .as.buffer =
                                {
                                    .size = sizeof(SceneUBO),
                                    .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                                }},
    [DESC_MODEL_SSBO]    = {.kind       = DESC_KIND_BUFFER,
                            .stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
                            .as.buffer =
                                {
                                    .size = sizeof(ModelSSBO) * MAX_MODEL_INSTANCES,
                                    .type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                                }},
    [DESC_SKINNING_SSBO] = {.kind       = DESC_KIND_BUFFER,
                            .stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
                            .as.buffer =
                                {
                                    .size = sizeof(SolPose) * MAX_MODEL_INSTANCES,
                                    .type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                                }},
    [DESC_SPHERE_SSBO]   = {.kind       = DESC_KIND_BUFFER,
                            .stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
                            .as.buffer =
                                {
                                    .size = sizeof(SphereSSBO) * MAX_QUAD_INSTANCES,
                                    .type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                                }},
    [DESC_QUAD_SSBO]     = {.kind       = DESC_KIND_BUFFER,
                            .stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
                            .as.buffer =
                                {
                                    .size = sizeof(QuadSSBO) * MAX_QUAD_INSTANCES,
                                    .type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                                }},
    [DESC_RIBBON_SSBO]   = {.kind       = DESC_KIND_BUFFER,
                            .stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
                            .as.buffer =
                                {
                                    .size = sizeof(RibbonSegSSBO) * MAX_QUAD_INSTANCES,
                                    .type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                                }},
    [DESC_FONT_SSBO]     = {.kind       = DESC_KIND_BUFFER,
                            .stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
                            .as.buffer =
                                {
                                    .size = sizeof(FontSSBO) * MAX_FONT_INSTANCES,
                                    .type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                                }},
    [DESC_RECT_SSBO]     = {.kind       = DESC_KIND_BUFFER,
                            .stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                            .as.buffer =
                                {
                                    .size = sizeof(RectSSBO) * MAX_RECT_INSTANCES,
                                    .type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                                }},
    [DESC_IMAGES]        = {.kind       = DESC_KIND_IMAGES,
                            .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
                            .as.image   = {.count = SOL_TEXTURE_COUNT}},
};

int Sol_Render_GPU_Init(void *hwnd, void *hInstance)
{
    solvkstate.currentFrame = 0;
    if (SolVkInstance(&solvkstate) != 0)
        return 1;
    if (SolVkSurface(&solvkstate, hwnd, hInstance) != 0)
        return 2;
    printf("RenderGPU step 2 passed\n");
    if (SolVkPhysicalDevice(&solvkstate) != 0)
        return 3;
    printf("RenderGPU step 3 passed\n");
    if (SolVkDevice(&solvkstate) != 0)
        return 4;
    printf("RenderGPU step 4 passed\n");
    if (SolVkSwapchain(&solvkstate) != 0)
        return 5;
    printf("RenderGPU step 5 passed\n");
    if (SolVkImageViews(&solvkstate) != 0)
        return 6;
    printf("RenderGPU step 6 passed\n");
    if (SolVkDepthResources(&solvkstate) != 0)
        return 7;
    printf("RenderGPU step 7 passed\n");
    if (SolVkCommandPool(&solvkstate) != 0)
        return 8;
    printf("RenderGPU step 8 passed\n");
    if (SolVkSyncObjects(&solvkstate) != 0)
        return 9;
    //    if (Sol_Render_UploadAll() != 0)
    //        return 10;
    printf("RenderGPU step 9 passed\n");
    if (Sol_Render_BuildPipes() != 0)
        return 11;

    return 0;
}

int Sol_Render_UploadAll()
{
    //    for (int i = 0; i < SOL_TEXTURE_COUNT; i++)
    //    {
    //        Sol_UploadImage(Sol_GetImage(i), i);
    //    }
    //
    //    for (int i = 0; i < MODELKIND_COUNT; i++)
    //    {
    //
    //    }
    return 0;
}

int Sol_Render_BuildPipes()
{
    printf("Building descriptors\n");
    for (int i = 0; i < DESC_COUNT; i++)
    {
        SolDescriptorConfig *cfg = &desc_config[i];
        printf("Desc:%d Size:%zu\n", i, cfg->as.buffer.size);
        if (cfg->kind == DESC_KIND_BUFFER)
        {
            Sol_BufferDescriptor_Build(&solvkstate, cfg, &descriptors[i]);
        }
        else if (cfg->kind == DESC_KIND_IMAGES)
        {
            printf("Image Descriptor build\n");
            Sol_ImageDescriptor_BuildLayout(&solvkstate, &image_array_descriptor);
            // Sol_ImageDescriptor_Build(&solvkstate, gpuImages, &image_array_descriptor);
        }
    }
    printf("Building pipelines\n");
    for (int i = 0; i < PIPE_COUNT; i++)
    {
        sollogf("Pipe:%d VertShader:%s\n", i, pipe_config[i].vertResource);
        sollogf("Pipe:%d FragShader:%s\n", i, pipe_config[i].fragResource);
        if (Sol_Pipeline_Build(&solvkstate, &pipe_config[i], &pipes[i]) != 0)
        {
            Sol_MessageBox("PIPE ERROR", NULL);
            return 10;
        }
    }

    printf("Building framebuffers\n");
    for (int i = 0; i < FRAMEBUFFER_COUNT; i++)
    {
        printf("Buffer:%d\n", i);
        Sol_CreateFrameBuffer(&solvkstate, buffer_config[i].size, buffer_config[i].stage, &frameBuffers[i]);
    }
    printf("Setting Ortho\n");
    Sol_Render_SetOrtho(solvkstate.swapchainExtent.width, solvkstate.swapchainExtent.height);

    return 0;
}

VkCommandBuffer Command_Buffer_Get()
{
    return solvkstate.commandBuffers[solvkstate.currentFrame];
}

void *Sol_GetDescriptorMapping(DescriptorId id)
{
    return descriptors[id].mapped[solvkstate.currentFrame];
}

SceneUBO *Sol_Render_GetNext_Scene()
{
    return Sol_GetDescriptorMapping(DESC_SCENE_UBO);
}

SolFrameBufferRef Sol_GetFrameBuffer(FrameBufferId id)
{
    u32 frame = solvkstate.currentFrame;
    return (SolFrameBufferRef){.buffers = &frameBuffers[id].buffers[frame], .mapped = frameBuffers[id].mapped[frame]};
}

float Sol_Render_GetAspect(void)
{
    if (solvkstate.swapchainExtent.height == 0)
        return 1.0f;
    return (float)solvkstate.swapchainExtent.width / (float)solvkstate.swapchainExtent.height;
}

void Sol_Render_Bind_Pipeline(VkCommandBuffer cmd, PipelineId id)
{
    if (id == boundPipeline)
        return;

    SolPipe *pipe = &pipes[id];
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe->pipeline);

    SolPipelineConfig *cfg = &pipe_config[id];

    if (cfg->descCount > 0)
    {
        VkDescriptorSet sets[8];
        for (int i = 0; i < cfg->descCount; i++)
        {
            DescriptorId did = cfg->descId[i];
            if (desc_config[did].kind == DESC_KIND_IMAGES)
                sets[i] = image_array_descriptor.set;
            else
                sets[i] = descriptors[did].sets[solvkstate.currentFrame];
        }

        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe->layout, 0, cfg->descCount, sets, 0, NULL);
    }

    boundPipeline = id;
}

void Sol_Render_SetOrtho(uint32_t width, uint32_t height)
{
    mat4s ortho = glms_ortho(0.0f, (float)width, (float)height, 0.0f, -100.0f, 100.0f);

    for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
    {
        OrthoUBO *ubo = descriptors[DESC_ORTHO_UBO].mapped[i];
        ubo->ortho2d  = ortho;
    }
}

void Remake_Swapchain(uint32_t width, uint32_t height)
{
    vkDeviceWaitIdle(solvkstate.device);

    // destroy old
    vkDestroyImageView(solvkstate.device, solvkstate.depthImageView, NULL);
    vkDestroyImage(solvkstate.device, solvkstate.depthImage, NULL);
    vkFreeMemory(solvkstate.device, solvkstate.depthMemory, NULL);

    for (int i = 0; i < solvkstate.swapchainImageCount; i++)
        vkDestroyImageView(solvkstate.device, solvkstate.swapchainImageViews[i], NULL);

    vkDestroySwapchainKHR(solvkstate.device, solvkstate.swapchain, NULL);

    SolVkSwapchain(&solvkstate);
    SolVkImageViews(&solvkstate);
    SolVkDepthResources(&solvkstate);
}

void Sol_Render_DrawModelsTransparent(ModelKind handle, uint32_t instanceCount, uint32_t firstInstance)
{
    VkCommandBuffer cmd = Command_Buffer_Get();
    Sol_Render_Bind_Pipeline(cmd, PIPE_MODEL_TRANSPARENT);
    SolGpuModel *model = &gpuModels[handle];
    for (int m = 0; m < model->mesh_count; m++)
    {
        vkCmdPushConstants(cmd, pipes[PIPE_MODEL_TRANSPARENT].layout, VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                           sizeof(SolMaterial), &model->meshes[m].material);
        VkDeviceSize offsets[] = {0};
        vkCmdBindVertexBuffers(cmd, 0, 1, &model->meshes[m].vertexBuffer, offsets);
        vkCmdBindIndexBuffer(cmd, model->meshes[m].indexBuffer, 0, VK_INDEX_TYPE_UINT32);
        vkCmdDrawIndexed(cmd, model->meshes[m].indexCount, instanceCount, 0, 0, firstInstance);
    }
}

void Sol_Render_DrawModels(ModelKind handle, uint32_t instanceCount, uint32_t firstInstance)
{
    VkCommandBuffer cmd = Command_Buffer_Get();
    Sol_Render_Bind_Pipeline(cmd, PIPE_MODEL);

    SolGpuModel *model = &gpuModels[handle];
    for (int m = 0; m < model->mesh_count; m++)
    {
        vkCmdPushConstants(cmd, pipes[PIPE_MODEL].layout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(SolMaterial),
                           &model->meshes[m].material);
        VkDeviceSize offsets[] = {0};
        vkCmdBindVertexBuffers(cmd, 0, 1, &model->meshes[m].vertexBuffer, offsets);
        vkCmdBindIndexBuffer(cmd, model->meshes[m].indexBuffer, 0, VK_INDEX_TYPE_UINT32);
        vkCmdDrawIndexed(cmd, model->meshes[m].indexCount, instanceCount, 0, 0, firstInstance);
    }
}

void Sol_Render_DrawModelsSkinned(ModelKind handle, uint32_t instanceCount, uint32_t firstInstance)
{
    VkCommandBuffer cmd = Command_Buffer_Get();
    Sol_Render_Bind_Pipeline(cmd, PIPE_MODEL_SKINNED);

    SolGpuModel *model = &gpuModels[handle];
    for (int m = 0; m < model->mesh_count; m++)
    {
        vkCmdPushConstants(cmd, pipes[PIPE_MODEL_SKINNED].layout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(SolMaterial),
                           &model->meshes[m].material);
        VkDeviceSize offsets[] = {0};
        vkCmdBindVertexBuffers(cmd, 0, 1, &model->meshes[m].vertexBuffer, offsets);
        vkCmdBindIndexBuffer(cmd, model->meshes[m].indexBuffer, 0, VK_INDEX_TYPE_UINT32);
        vkCmdDrawIndexed(cmd, model->meshes[m].indexCount, instanceCount, 0, 0, firstInstance);
    }
}

// void Sol_Render_DrawText(const char *str, Text2DDesc desc)
// {
//     VkCommandBuffer cmd = Command_Buffer_Get();
//     Sol_Render_Bind_Pipeline(cmd, PIPE_TEXT);

//     ShaderPushTexts texts = Prepare_Text(str, desc);
//     for (int i = 0; i < texts.count; i++)
//     {
//         vkCmdPushConstants(cmd, pipes[PIPE_TEXT].layout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(ShaderPushText),
//                            (texts.push + i));
//         vkCmdDraw(cmd, 6, 1, 0, 0);
//     }
// }

void Sol_Begin_Draw()
{
    boundPipeline = -1;
    vkWaitForFences(solvkstate.device, 1, &solvkstate.inFlightFences[solvkstate.currentFrame], VK_TRUE, UINT64_MAX);
    vkResetFences(solvkstate.device, 1, &solvkstate.inFlightFences[solvkstate.currentFrame]);

    vkAcquireNextImageKHR(solvkstate.device, solvkstate.swapchain, UINT64_MAX,
                          solvkstate.imageAvailableSemaphores[solvkstate.currentFrame], VK_NULL_HANDLE,
                          &solvkstate.currentImageIndex);

    VkCommandBuffer currentCmd = solvkstate.commandBuffers[solvkstate.currentFrame];
    vkResetCommandBuffer(currentCmd, 0);

    VkCommandBufferBeginInfo beginInfo = {0};
    beginInfo.sType                    = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    vkBeginCommandBuffer(currentCmd, &beginInfo);

    VkImageMemoryBarrier depthBarrier        = {0};
    depthBarrier.sType                       = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    depthBarrier.oldLayout                   = VK_IMAGE_LAYOUT_UNDEFINED;
    depthBarrier.newLayout                   = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    depthBarrier.srcQueueFamilyIndex         = VK_QUEUE_FAMILY_IGNORED;
    depthBarrier.dstQueueFamilyIndex         = VK_QUEUE_FAMILY_IGNORED;
    depthBarrier.image                       = solvkstate.depthImage;
    depthBarrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
    depthBarrier.subresourceRange.levelCount = 1;
    depthBarrier.subresourceRange.layerCount = 1;
    depthBarrier.srcAccessMask               = 0;
    depthBarrier.dstAccessMask               = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    vkCmdPipelineBarrier(currentCmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT, 0,
                         0, NULL, 0, NULL, 1, &depthBarrier);

    // clear depth
    VkClearValue depthClear       = {0};
    depthClear.depthStencil.depth = 1.0f;

    VkRenderingAttachmentInfo depthAttachment = {0};
    depthAttachment.clearValue                = depthClear;
    depthAttachment.sType                     = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    depthAttachment.imageView                 = solvkstate.depthImageView;
    depthAttachment.imageLayout               = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    depthAttachment.loadOp                    = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depthAttachment.storeOp                   = VK_ATTACHMENT_STORE_OP_DONT_CARE;

    // transition → color attachment
    VkImageMemoryBarrier toRender        = {0};
    toRender.sType                       = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    toRender.oldLayout                   = VK_IMAGE_LAYOUT_UNDEFINED;
    toRender.newLayout                   = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    toRender.srcQueueFamilyIndex         = VK_QUEUE_FAMILY_IGNORED;
    toRender.dstQueueFamilyIndex         = VK_QUEUE_FAMILY_IGNORED;
    toRender.image                       = solvkstate.swapchainImages[solvkstate.currentImageIndex];
    toRender.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    toRender.subresourceRange.levelCount = 1;
    toRender.subresourceRange.layerCount = 1;
    toRender.srcAccessMask               = 0;
    toRender.dstAccessMask               = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    vkCmdPipelineBarrier(currentCmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                         0, 0, NULL, 0, NULL, 1, &toRender);

    VkClearValue clearColor = {{RENDER_CLEAR_COLOR}};

    VkRenderingAttachmentInfo colorAttachment = {0};
    colorAttachment.sType                     = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    colorAttachment.imageView                 = solvkstate.swapchainImageViews[solvkstate.currentImageIndex];
    colorAttachment.imageLayout               = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colorAttachment.loadOp                    = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colorAttachment.storeOp                   = VK_ATTACHMENT_STORE_OP_STORE;
    colorAttachment.clearValue                = clearColor;

    VkRenderingInfo renderingInfo      = {0};
    renderingInfo.sType                = VK_STRUCTURE_TYPE_RENDERING_INFO;
    renderingInfo.renderArea.extent    = solvkstate.swapchainExtent;
    renderingInfo.layerCount           = 1;
    renderingInfo.colorAttachmentCount = 1;
    renderingInfo.pColorAttachments    = &colorAttachment;
    renderingInfo.pDepthAttachment     = &depthAttachment;

    vkCmdBeginRendering(currentCmd, &renderingInfo);

    VkViewport viewport = {0};
    viewport.x          = 0.0f;
    viewport.y          = (float)solvkstate.swapchainExtent.height;
    viewport.width      = (float)solvkstate.swapchainExtent.width;
    viewport.height     = -(float)solvkstate.swapchainExtent.height;
    viewport.minDepth   = 0.0f;
    viewport.maxDepth   = 1.0f;
    vkCmdSetViewport(currentCmd, 0, 1, &viewport);

    VkRect2D scissor = {0};
    scissor.extent   = solvkstate.swapchainExtent;
    vkCmdSetScissor(currentCmd, 0, 1, &scissor);

    GameUtilUBO *util = descriptors[DESC_GAME_UBO].mapped[solvkstate.currentFrame];
    util->gameTime    = solState.appTime;
}

void Sol_End_Draw()
{
    VkCommandBuffer currentCmd = solvkstate.commandBuffers[solvkstate.currentFrame];
    vkCmdEndRendering(currentCmd);

    // transition → present
    VkImageMemoryBarrier toPresent        = {0};
    toPresent.sType                       = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    toPresent.oldLayout                   = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    toPresent.newLayout                   = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    toPresent.srcQueueFamilyIndex         = VK_QUEUE_FAMILY_IGNORED;
    toPresent.dstQueueFamilyIndex         = VK_QUEUE_FAMILY_IGNORED;
    toPresent.image                       = solvkstate.swapchainImages[solvkstate.currentImageIndex];
    toPresent.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    toPresent.subresourceRange.levelCount = 1;
    toPresent.subresourceRange.layerCount = 1;
    toPresent.srcAccessMask               = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    toPresent.dstAccessMask               = 0;
    vkCmdPipelineBarrier(currentCmd, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                         VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0, 0, NULL, 0, NULL, 1, &toPresent);

    vkEndCommandBuffer(currentCmd);

    VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;

    VkSubmitInfo submitInfo         = {0};
    submitInfo.sType                = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.waitSemaphoreCount   = 1;
    submitInfo.pWaitSemaphores      = &solvkstate.imageAvailableSemaphores[solvkstate.currentFrame];
    submitInfo.pWaitDstStageMask    = &waitStage;
    submitInfo.commandBufferCount   = 1;
    submitInfo.pCommandBuffers      = &currentCmd;
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores    = &solvkstate.renderFinishedSemaphores[solvkstate.currentFrame];

    vkQueueSubmit(solvkstate.graphicsQueue, 1, &submitInfo, solvkstate.inFlightFences[solvkstate.currentFrame]);

    VkPresentInfoKHR presentInfo   = {0};
    presentInfo.sType              = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores    = &solvkstate.renderFinishedSemaphores[solvkstate.currentFrame];
    presentInfo.swapchainCount     = 1;
    presentInfo.pSwapchains        = &solvkstate.swapchain;
    presentInfo.pImageIndices      = &solvkstate.currentImageIndex;

    vkQueuePresentKHR(solvkstate.graphicsQueue, &presentInfo);

    solvkstate.currentFrame = (solvkstate.currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
}

int Sol_Pipeline_Build(SolVkState *vkstate, SolPipelineConfig *config, SolPipe *out)
{
    if (!config)
        return 0;
    VkResult r;
    VkDescriptorSetLayout layouts[DESC_COUNT];
    u32 layoutCount = 0;
    for (int i = 0; i < config->descCount; i++)
    {
        DescriptorId id = config->descId[i];
        if (desc_config[id].kind == DESC_KIND_IMAGES)
            layouts[layoutCount++] = image_array_descriptor.layout;
        else
            layouts[layoutCount++] = descriptors[id].layout;
    }

    // --- load shader bytecode ---
    SolResource vertRes = Sol_LoadResource("shaders/", config->vertResource);
    SolResource fragRes = Sol_LoadResource("shaders/", config->fragResource);

    sollogf("vert size=%zu frag size=%zu magic=%08x", vertRes.size, fragRes.size,
            fragRes.data ? *(uint32_t *)fragRes.data : 0);
    if (!vertRes.data || !fragRes.data)
        return 1;

    // --- create shader modules ---
    VkShaderModuleCreateInfo vertModuleInfo = {0};
    vertModuleInfo.sType                    = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    vertModuleInfo.codeSize                 = vertRes.size;
    vertModuleInfo.pCode                    = (uint32_t *)vertRes.data;

    VkShaderModuleCreateInfo fragModuleInfo = {0};
    fragModuleInfo.sType                    = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    fragModuleInfo.codeSize                 = fragRes.size;
    fragModuleInfo.pCode                    = (uint32_t *)fragRes.data;

    VkShaderModule vertModule, fragModule;
    r = vkCreateShaderModule(vkstate->device, &vertModuleInfo, NULL, &vertModule);
    if (r != VK_SUCCESS)
    {
        sollogf("vert module failed: %d\n", r);
        return 1;
    }

    r = vkCreateShaderModule(vkstate->device, &fragModuleInfo, NULL, &fragModule);
    if (r != VK_SUCCESS)
    {
        sollogf("frag module failed: %d\n", r);
        return 1;
    }

    // --- shader stages ---
    VkPipelineShaderStageCreateInfo vertStage = {0};
    vertStage.sType                           = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    vertStage.stage                           = VK_SHADER_STAGE_VERTEX_BIT;
    vertStage.module                          = vertModule;
    vertStage.pName                           = "main";

    VkPipelineShaderStageCreateInfo fragStage = {0};
    fragStage.sType                           = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    fragStage.stage                           = VK_SHADER_STAGE_FRAGMENT_BIT;
    fragStage.module                          = fragModule;
    fragStage.pName                           = "main";

    VkPipelineShaderStageCreateInfo stages[] = {vertStage, fragStage};

    VkVertexInputBindingDescription binding = {
        .binding   = 0,
        .inputRate = VK_VERTEX_INPUT_RATE_VERTEX,
    };
    VkVertexInputAttributeDescription attrs[5] = {0};
    uint32_t attrCount                         = 0;
    uint32_t bindingCount                      = 1;

    if (config->type == VERTEX_TRI)
    {
        binding.stride = sizeof(SolVertex);
        attrs[0]       = (VkVertexInputAttributeDescription){
            .location = 0, .binding = 0, .format = VK_FORMAT_R32G32B32_SFLOAT, .offset = offsetof(SolVertex, position)};
        attrs[1] = (VkVertexInputAttributeDescription){
            .location = 1, .binding = 0, .format = VK_FORMAT_R32G32B32_SFLOAT, .offset = offsetof(SolVertex, normal)};
        attrs[2] = (VkVertexInputAttributeDescription){
            .location = 2, .binding = 0, .format = VK_FORMAT_R32G32_SFLOAT, .offset = offsetof(SolVertex, uv)};
        attrCount = 3;
    }
    else if (config->type == VERTEX_POINT)
    {
        binding.stride = sizeof(RenderVert);
        attrs[0]       = (VkVertexInputAttributeDescription){
            .location = 0, .binding = 0, .format = VK_FORMAT_R32G32B32_SFLOAT, .offset = offsetof(RenderVert, pos)};
        attrs[1] = (VkVertexInputAttributeDescription){
            .location = 1, .binding = 0, .format = VK_FORMAT_R32G32B32_SFLOAT, .offset = offsetof(RenderVert, color)};
        attrCount = 2;
    }
    else if (config->type == VERTEX_SKINNED)
    {
        binding.stride = sizeof(SolVertex);

        attrs[0] = (VkVertexInputAttributeDescription){
            .location = 0, .binding = 0, .format = VK_FORMAT_R32G32B32_SFLOAT, .offset = offsetof(SolVertex, position)};
        attrs[1] = (VkVertexInputAttributeDescription){
            .location = 1, .binding = 0, .format = VK_FORMAT_R32G32B32_SFLOAT, .offset = offsetof(SolVertex, normal)};
        attrs[2] = (VkVertexInputAttributeDescription){
            .location = 2, .binding = 0, .format = VK_FORMAT_R32G32_SFLOAT, .offset = offsetof(SolVertex, uv)};
        attrs[3]  = (VkVertexInputAttributeDescription){.location = 3,
                                                        .binding  = 0,
                                                        .format   = VK_FORMAT_R32G32B32A32_UINT,
                                                        .offset   = offsetof(SolVertex, boneIndices)};
        attrs[4]  = (VkVertexInputAttributeDescription){.location = 4,
                                                        .binding  = 0,
                                                        .format   = VK_FORMAT_R32G32B32A32_SFLOAT,
                                                        .offset   = offsetof(SolVertex, boneWeights)};
        attrCount = 5;
    }
    else
    {
        bindingCount = 0;
    }

    // --- vertex input ---
    VkPipelineVertexInputStateCreateInfo vertexInput = {0};
    vertexInput.sType                                = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertexInput.vertexBindingDescriptionCount        = bindingCount;
    vertexInput.pVertexBindingDescriptions           = bindingCount ? &binding : NULL;
    vertexInput.vertexAttributeDescriptionCount      = attrCount;
    vertexInput.pVertexAttributeDescriptions         = attrCount ? attrs : NULL;

    // --- input assembly (what shape to draw) ---
    VkPipelineInputAssemblyStateCreateInfo inputAssembly = {0};
    inputAssembly.sType                                  = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inputAssembly.topology                               = config->primitiveTopology;

    // --- viewport and scissor (dynamic so we can resize) ---
    VkPipelineViewportStateCreateInfo viewportState = {0};
    viewportState.sType                             = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportState.viewportCount                     = 1;
    viewportState.scissorCount                      = 1;

    // --- rasterizer ---
    VkPipelineRasterizationStateCreateInfo rasterizer = {0};
    rasterizer.sType                                  = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizer.polygonMode                            = VK_POLYGON_MODE_FILL;
    rasterizer.cullMode                               = config->cullMode;
    rasterizer.frontFace                              = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rasterizer.lineWidth                              = 1.0f;

    // --- multisampling (disabled) ---
    VkPipelineMultisampleStateCreateInfo multisampling = {0};
    multisampling.sType                                = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.rasterizationSamples                 = VK_SAMPLE_COUNT_1_BIT;

    // --- color blending (no blending, just write output) ---
    VkPipelineColorBlendAttachmentState colorBlendAttachment = {0};
    colorBlendAttachment.colorWriteMask =
        VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT; //| VK_COLOR_COMPONENT_A_BIT;
    if (config->blendMode != BLEND_NONE)
    {
        colorBlendAttachment.blendEnable         = VK_TRUE;
        colorBlendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
        colorBlendAttachment.dstColorBlendFactor =
            (config->blendMode == BLEND_ADDITIVE) ? VK_BLEND_FACTOR_ONE : VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        colorBlendAttachment.colorBlendOp        = VK_BLEND_OP_ADD;
        colorBlendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        colorBlendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
        colorBlendAttachment.alphaBlendOp        = VK_BLEND_OP_ADD;
    }

    VkPipelineColorBlendStateCreateInfo colorBlending = {0};
    colorBlending.sType                               = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    colorBlending.attachmentCount                     = 1;
    colorBlending.pAttachments                        = &colorBlendAttachment;

    // --- dynamic state (viewport and scissor set at draw time) ---
    VkDynamicState dynamicStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};

    VkPipelineDynamicStateCreateInfo dynamicState = {0};
    dynamicState.sType                            = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamicState.dynamicStateCount                = 2;
    dynamicState.pDynamicStates                   = dynamicStates;

    VkPushConstantRange pushRange = {0};
    pushRange.stageFlags          = config->pushStageFlags;
    pushRange.offset              = 0;
    pushRange.size                = config->pushRangeSize;

    // layout
    VkPipelineLayoutCreateInfo pipelineLayoutInfo = {0};
    pipelineLayoutInfo.sType                      = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutInfo.setLayoutCount             = layoutCount;
    pipelineLayoutInfo.pSetLayouts                = layouts;
    pipelineLayoutInfo.pushConstantRangeCount     = config->pushRangeSize > 0 ? 1 : 0;
    pipelineLayoutInfo.pPushConstantRanges        = config->pushRangeSize > 0 ? &pushRange : NULL;
    r = vkCreatePipelineLayout(vkstate->device, &pipelineLayoutInfo, NULL, &out->layout);
    if (r != VK_SUCCESS)
    {
        sollogf("layout failed: %d\n", r);
        return 1;
    }
    // --- dynamic rendering info (replaces render pass) ---
    VkPipelineRenderingCreateInfo renderingInfo = {0};
    renderingInfo.sType                         = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
    renderingInfo.colorAttachmentCount          = 1;
    renderingInfo.pColorAttachmentFormats       = &vkstate->swapchainImageFormat;
    renderingInfo.depthAttachmentFormat         = config->depthTest ? VK_FORMAT_D32_SFLOAT : VK_FORMAT_UNDEFINED;

    // ---- depth stencil ----
    VkPipelineDepthStencilStateCreateInfo depthStencil = {0};
    depthStencil.sType                                 = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depthStencil.depthTestEnable                       = config->depthTest ? VK_TRUE : VK_FALSE;
    depthStencil.depthWriteEnable                      = config->depthWrite ? VK_TRUE : VK_FALSE;
    depthStencil.depthCompareOp        = config->depthCompareOp != 0 ? config->depthCompareOp : VK_COMPARE_OP_LESS;
    depthStencil.depthBoundsTestEnable = VK_FALSE;
    depthStencil.stencilTestEnable     = VK_FALSE;

    // --- create the pipeline ---
    VkGraphicsPipelineCreateInfo pipelineInfo = {0};
    pipelineInfo.sType                        = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipelineInfo.pNext                        = &renderingInfo;
    pipelineInfo.stageCount                   = 2;
    pipelineInfo.pStages                      = stages;
    pipelineInfo.pVertexInputState            = &vertexInput;
    pipelineInfo.pInputAssemblyState          = &inputAssembly;
    pipelineInfo.pViewportState               = &viewportState;
    pipelineInfo.pRasterizationState          = &rasterizer;
    pipelineInfo.pMultisampleState            = &multisampling;
    pipelineInfo.pColorBlendState             = &colorBlending;
    pipelineInfo.pDynamicState                = &dynamicState;
    pipelineInfo.pDepthStencilState           = &depthStencil;
    pipelineInfo.layout                       = out->layout;

    VkResult result =
        vkCreateGraphicsPipelines(vkstate->device, VK_NULL_HANDLE, 1, &pipelineInfo, NULL, &out->pipeline);
    if (result != VK_SUCCESS)
    {
        Sol_MessageBox("Failed to create graphics pipeline", "Error");
        return 1;
    }

    // shader modules no longer needed after pipeline creation
    vkDestroyShaderModule(vkstate->device, vertModule, NULL);
    vkDestroyShaderModule(vkstate->device, fragModule, NULL);

    return 0;
}

int Sol_ImageDescriptor_Build(SolVkState *vkstate, SolGpuImage *images, SolImageDescriptor *out)
{
    VkDescriptorSetLayoutBinding binding = {
        .binding         = 0,
        .descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
        .descriptorCount = SOL_TEXTURE_COUNT,
        .stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT,
    };
    VkDescriptorSetLayoutCreateInfo layoutInfo = {
        .sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .bindingCount = 1,
        .pBindings    = &binding,
    };
    vkCreateDescriptorSetLayout(vkstate->device, &layoutInfo, NULL, &out->layout);

    VkDescriptorPoolSize poolSize = {
        .type            = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
        .descriptorCount = SOL_TEXTURE_COUNT,
    };
    VkDescriptorPoolCreateInfo poolInfo = {
        .sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .maxSets       = 1,
        .poolSizeCount = 1,
        .pPoolSizes    = &poolSize,
    };
    vkCreateDescriptorPool(vkstate->device, &poolInfo, NULL, &out->pool);

    VkDescriptorSetAllocateInfo allocInfo = {
        .sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .descriptorPool     = out->pool,
        .descriptorSetCount = 1,
        .pSetLayouts        = &out->layout,
    };

    vkAllocateDescriptorSets(vkstate->device, &allocInfo, &out->set);

    VkDescriptorImageInfo imageInfo[SOL_TEXTURE_COUNT];
    for (int i = 0; i < SOL_TEXTURE_COUNT; i++)
    {
        imageInfo[i].sampler     = images[i].sampler;
        imageInfo[i].imageView   = images[i].view;
        imageInfo[i].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    }

    VkWriteDescriptorSet write = {
        .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .dstSet          = out->set,
        .dstBinding      = 0,
        .dstArrayElement = 0,
        .descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
        .descriptorCount = SOL_TEXTURE_COUNT,
        .pImageInfo      = imageInfo,
    };
    vkUpdateDescriptorSets(vkstate->device, 1, &write, 0, NULL);

    return 0;
}

int Sol_BufferDescriptor_Build(SolVkState *vkstate, const SolDescriptorConfig *config, ScBufferDescriptor *out)
{
    VkDeviceSize size             = config->as.buffer.size;
    VkDescriptorType type         = config->as.buffer.type;
    VkShaderStageFlags stageFlags = config->stageFlags;

    // 1. Descriptor set layout
    VkDescriptorSetLayoutBinding binding = {
        .binding         = 0,
        .descriptorType  = type,
        .descriptorCount = 1,
        .stageFlags      = stageFlags,
    };
    VkDescriptorSetLayoutCreateInfo layoutInfo = {
        .sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .bindingCount = 1,
        .pBindings    = &binding,
    };
    vkCreateDescriptorSetLayout(vkstate->device, &layoutInfo, NULL, &out->layout);

    // 2. Descriptor pool
    VkDescriptorPoolSize poolSize = {
        .type            = type,
        .descriptorCount = MAX_FRAMES_IN_FLIGHT,
    };
    VkDescriptorPoolCreateInfo poolInfo = {
        .sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .maxSets       = MAX_FRAMES_IN_FLIGHT,
        .poolSizeCount = 1,
        .pPoolSizes    = &poolSize,
    };
    vkCreateDescriptorPool(vkstate->device, &poolInfo, NULL, &out->pool);

    // 3. Per-frame: buffer + memory + map + descriptor set + write
    VkBufferUsageFlags usage = (type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER) ? VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT
                                                                           : VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;

    for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
    {
        SolCreateBuffer(vkstate, size, usage,
                        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &out->buffers[i],
                        &out->memory[i]);

        vkMapMemory(vkstate->device, out->memory[i], 0, VK_WHOLE_SIZE, 0, &out->mapped[i]);

        VkDescriptorSetAllocateInfo allocInfo = {
            .sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
            .descriptorPool     = out->pool,
            .descriptorSetCount = 1,
            .pSetLayouts        = &out->layout,
        };
        vkAllocateDescriptorSets(vkstate->device, &allocInfo, &out->sets[i]);

        VkDescriptorBufferInfo bufInfo = {
            .buffer = out->buffers[i],
            .offset = 0,
            .range  = size,
        };
        VkWriteDescriptorSet write = {
            .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet          = out->sets[i],
            .dstBinding      = 0,
            .descriptorType  = type,
            .descriptorCount = 1,
            .pBufferInfo     = &bufInfo,
        };
        vkUpdateDescriptorSets(vkstate->device, 1, &write, 0, NULL);
    }

    return 0;
}

void Sol_Render_UploadModel(SolModelData *model, u32 kind)
{
    // 1. Pre-cleanup to prevent memory leaks if overwriting an existing ID
    if (gpuModels[kind].meshes != NULL)
        free(gpuModels[kind].meshes);

    if (!model || model->mesh_count < 1)
        return;
    SolGpuModel gpuModel = {0};
    gpuModel.mesh_count  = model->mesh_count;
    gpuModel.meshes      = malloc(sizeof(SolGpuMesh) * model->mesh_count);

    // 2. Calculate total memory needed for a single staging allocation
    VkDeviceSize totalSize = 0;
    totalSize += sizeof(SolVertex) * model->vertex_count;
    totalSize += sizeof(uint32_t) * model->indice_count;

    // 3. Create a single staging buffer for all data
    VkBuffer stagingBuffer;
    VkDeviceMemory stagingMemory;
    SolCreateBuffer(&solvkstate, totalSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                    VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &stagingBuffer,
                    &stagingMemory);

    // 4. Map once and copy everything
    void *data;
    vkMapMemory(solvkstate.device, stagingMemory, 0, totalSize, 0, &data);

    VkDeviceSize verticesSize = sizeof(SolVertex) * model->vertex_count;
    VkDeviceSize indicesSize  = sizeof(uint32_t) * model->indice_count;
    memcpy((uint8_t *)data, model->vertices, verticesSize);
    memcpy((uint8_t *)data + verticesSize, model->indices, indicesSize);

    vkUnmapMemory(solvkstate.device, stagingMemory);

    // 5. Setup single command buffer for batch transfer
    VkCommandBufferAllocateInfo allocInfo = {.sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
                                             .level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
                                             .commandPool        = solvkstate.commandPool,
                                             .commandBufferCount = 1};
    VkCommandBuffer copyCmd;
    vkAllocateCommandBuffers(solvkstate.device, &allocInfo, &copyCmd);

    VkCommandBufferBeginInfo beginInfo = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
                                          .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};
    vkBeginCommandBuffer(copyCmd, &beginInfo);

    // 6. Create GPU buffers and record copy commands
    for (int m = 0; m < model->mesh_count; m++)
    {
        SolMesh *src    = &model->meshes[m];
        SolGpuMesh *dst = &gpuModel.meshes[m];
        dst->indexCount = src->indexCount;
        dst->material   = src->material;

        VkDeviceSize vSize = sizeof(SolVertex) * src->vertexCount;
        VkDeviceSize iSize = sizeof(uint32_t) * src->indexCount;

        VkDeviceSize vSrcOffset = sizeof(SolVertex) * src->vertexOffset;
        VkDeviceSize iSrcOffset = verticesSize + sizeof(uint32_t) * src->indexOffset;
        // Create Device Local Buffers
        SolCreateBuffer(&solvkstate, vSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &dst->vertexBuffer, &dst->vertexMemory);
        SolCreateBuffer(&solvkstate, iSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
                        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &dst->indexBuffer, &dst->indexMemory);

        // Record Copies
        VkBufferCopy vCopy = {.srcOffset = vSrcOffset, .dstOffset = 0, .size = vSize};
        vkCmdCopyBuffer(copyCmd, stagingBuffer, dst->vertexBuffer, 1, &vCopy);

        VkBufferCopy iCopy = {.srcOffset = iSrcOffset, .dstOffset = 0, .size = iSize};
        vkCmdCopyBuffer(copyCmd, stagingBuffer, dst->indexBuffer, 1, &iCopy);
    }

    vkEndCommandBuffer(copyCmd);

    // TODO POOL AND UPLOAD AT ONCE

    // 7. Submit and wait ONCE
    VkSubmitInfo submitInfo = {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = &copyCmd};
    vkQueueSubmit(solvkstate.graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE);
    vkQueueWaitIdle(solvkstate.graphicsQueue);

    // 8. Clean up temporary staging resources
    vkFreeCommandBuffers(solvkstate.device, solvkstate.commandPool, 1, &copyCmd);
    vkDestroyBuffer(solvkstate.device, stagingBuffer, NULL);
    vkFreeMemory(solvkstate.device, stagingMemory, NULL);

    gpuModels[kind] = gpuModel;
    printf("SolVk: Uploaded Model %d (%d meshes)\n", kind, gpuModel.mesh_count);
}

void Sol_Render_UploadImage(u32 width, u32 height, const void *pixels, u32 id, u8 unorm)
{
    int format = unorm ? VK_FORMAT_R8G8B8A8_UNORM : VK_FORMAT_R8G8B8A8_SRGB;

    SolGpuImage *out    = &gpuImages[id];
    SolVkState *vkstate = &solvkstate;

    VkDeviceSize imageSize = width * height * 4; // assumes 4 bytes per pixel
    printf("VULKAN UPLOAD: ID %u, Dim: %ux%u, Format: %s, Pixels Ptr: %p\n", id, width, height,
           (format == VK_FORMAT_R8G8B8A8_SRGB ? "sRGB" : "UNORM"), pixels);
    // 1. Staging buffer
    VkBuffer staging;
    VkDeviceMemory stagingMem;
    if (SolCreateBuffer(&solvkstate, imageSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &staging,
                        &stagingMem) != 0)
        return;

    void *mapped;
    vkMapMemory(solvkstate.device, stagingMem, 0, imageSize, 0, &mapped);
    memcpy(mapped, pixels, imageSize);
    vkUnmapMemory(solvkstate.device, stagingMem);

    // 2. Create image
    VkImageCreateInfo imageInfo = {
        .sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType     = VK_IMAGE_TYPE_2D,
        .format        = format,
        .extent        = {width, height, 1},
        .mipLevels     = 1,
        .arrayLayers   = 1,
        .samples       = VK_SAMPLE_COUNT_1_BIT,
        .tiling        = VK_IMAGE_TILING_OPTIMAL,
        .usage         = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
        .sharingMode   = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    vkCreateImage(vkstate->device, &imageInfo, NULL, &out->image);

    // 3. Allocate and bind memory
    VkMemoryRequirements memReqs;
    vkGetImageMemoryRequirements(vkstate->device, out->image, &memReqs);

    uint32_t memIndex;
    if (SolFindMemoryType(vkstate->physicalDevice, memReqs.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                          &memIndex) != 0)
    {
        vkDestroyImage(vkstate->device, out->image, NULL);
        vkDestroyBuffer(vkstate->device, staging, NULL);
        vkFreeMemory(vkstate->device, stagingMem, NULL);
        return;
    }

    VkMemoryAllocateInfo allocInfo = {
        .sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize  = memReqs.size,
        .memoryTypeIndex = memIndex,
    };
    vkAllocateMemory(vkstate->device, &allocInfo, NULL, &out->memory);
    vkBindImageMemory(vkstate->device, out->image, out->memory, 0);

    // 4. Transfer via one-time command buffer
    VkCommandBufferAllocateInfo cmdAlloc = {
        .sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool        = vkstate->commandPool,
        .level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = 1,
    };
    VkCommandBuffer cmd;
    vkAllocateCommandBuffers(vkstate->device, &cmdAlloc, &cmd);

    VkCommandBufferBeginInfo beginInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
    };
    vkBeginCommandBuffer(cmd, &beginInfo);

    // Transition: undefined → transfer dst
    VkImageMemoryBarrier toTransfer = {
        .sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
        .oldLayout           = VK_IMAGE_LAYOUT_UNDEFINED,
        .newLayout           = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image               = out->image,
        .subresourceRange    = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1},
        .srcAccessMask       = 0,
        .dstAccessMask       = VK_ACCESS_TRANSFER_WRITE_BIT,
    };
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0, NULL, 1,
                         &toTransfer);

    // Copy buffer → image
    VkBufferImageCopy region = {
        .imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1},
        .imageExtent      = {width, height, 1},
    };
    vkCmdCopyBufferToImage(cmd, staging, out->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

    // Transition: transfer dst → shader read
    VkImageMemoryBarrier toRead = {
        .sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
        .oldLayout           = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        .newLayout           = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image               = out->image,
        .subresourceRange    = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1},
        .srcAccessMask       = VK_ACCESS_TRANSFER_WRITE_BIT,
        .dstAccessMask       = VK_ACCESS_SHADER_READ_BIT,
    };
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, NULL, 0,
                         NULL, 1, &toRead);

    vkEndCommandBuffer(cmd);

    VkSubmitInfo submitInfo = {
        .sType              = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .commandBufferCount = 1,
        .pCommandBuffers    = &cmd,
    };
    vkQueueSubmit(vkstate->graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE);
    vkQueueWaitIdle(vkstate->graphicsQueue);

    // 5. Cleanup staging
    vkFreeCommandBuffers(vkstate->device, vkstate->commandPool, 1, &cmd);
    vkDestroyBuffer(vkstate->device, staging, NULL);
    vkFreeMemory(vkstate->device, stagingMem, NULL);

    // 6. Image view
    VkImageViewCreateInfo viewInfo = {
        .sType            = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image            = out->image,
        .viewType         = VK_IMAGE_VIEW_TYPE_2D,
        .format           = format,
        .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1},
    };
    vkCreateImageView(vkstate->device, &viewInfo, NULL, &out->view);

    // 7. Sampler
    VkSamplerCreateInfo samplerInfo = {
        .sType        = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter    = VK_FILTER_LINEAR,
        .minFilter    = VK_FILTER_LINEAR,
        .mipmapMode   = VK_SAMPLER_MIPMAP_MODE_LINEAR,
        .addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT, // image_upload[id].Uwrap ? image_upload[id].Uwrap :
                                                        // VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT,
        .addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT,
    };
    vkCreateSampler(vkstate->device, &samplerInfo, NULL, &out->sampler);

    Sol_ImageDescriptor_UpdateSlot(&solvkstate, &image_array_descriptor, out, id);

    return;
}

#define MAX_BINDLESS_TEXTURES 128

// Called at pipe build time — no images needed
int Sol_ImageDescriptor_BuildLayout(SolVkState *vkstate, SolImageDescriptor *out)
{
    VkDescriptorBindingFlags bindingFlags =
        VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT;

    VkDescriptorSetLayoutBindingFlagsCreateInfo flagsInfo = {
        .sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO,
        .bindingCount  = 1,
        .pBindingFlags = &bindingFlags,
    };
    VkDescriptorSetLayoutBinding binding = {
        .binding         = 0,
        .descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
        .descriptorCount = MAX_BINDLESS_TEXTURES,
        .stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT,
    };
    VkDescriptorSetLayoutCreateInfo layoutInfo = {
        .sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .pNext        = &flagsInfo,
        .flags        = VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT,
        .bindingCount = 1,
        .pBindings    = &binding,
    };
    vkCreateDescriptorSetLayout(vkstate->device, &layoutInfo, NULL, &out->layout);

    VkDescriptorPoolSize poolSize = {
        .type            = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
        .descriptorCount = MAX_BINDLESS_TEXTURES,
    };
    VkDescriptorPoolCreateInfo poolInfo = {
        .sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .flags         = VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT,
        .maxSets       = 1,
        .poolSizeCount = 1,
        .pPoolSizes    = &poolSize,
    };
    vkCreateDescriptorPool(vkstate->device, &poolInfo, NULL, &out->pool);

    VkDescriptorSetAllocateInfo allocInfo = {
        .sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .descriptorPool     = out->pool,
        .descriptorSetCount = 1,
        .pSetLayouts        = &out->layout,
    };
    vkAllocateDescriptorSets(vkstate->device, &allocInfo, &out->set);

    return 0;
}

// Called whenever a single texture finishes loading
void Sol_ImageDescriptor_UpdateSlot(SolVkState *vkstate, SolImageDescriptor *desc, SolGpuImage *image, u32 slotIndex)
{

    VkDescriptorImageInfo imageInfo = {
        .sampler     = image->sampler,
        .imageView   = image->view,
        .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
    };
    VkWriteDescriptorSet write = {
        .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .dstSet          = desc->set,
        .dstBinding      = 0,
        .dstArrayElement = slotIndex, // just this one slot
        .descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
        .descriptorCount = 1,
        .pImageInfo      = &imageInfo,
    };
    vkUpdateDescriptorSets(vkstate->device, 1, &write, 0, NULL);
}

void Sol_Render_DrawLines(const SolLine *lines, int count, size_t stride)
{
    if (count <= 0 || !lines)
        return;
    if (stride == 0)
    {
        stride = sizeof(SolLine);
    }
    SolFrameBufferRef ref = Sol_GetFrameBuffer(FRAMEBUFFER_VERT);
    RenderVert *verts     = (RenderVert *)ref.mapped;

    const uint8_t *ptr = (const uint8_t *)lines;
    for (int i = 0; i < count; i++)
    {
        const SolLine *line = (const SolLine *)(ptr + i * stride);
        verts[i * 2 + 0]    = (RenderVert){.pos = line->a, .color = line->aColor};
        verts[i * 2 + 1]    = (RenderVert){.pos = line->b, .color = line->bColor};
    }

    VkCommandBuffer cmd = Command_Buffer_Get();
    Sol_Render_Bind_Pipeline(cmd, PIPE_LINE);

    VkDeviceSize offset = 0;
    vkCmdBindVertexBuffers(cmd, 0, 1, ref.buffers, &offset);

    vkCmdDraw(cmd, count * 2, 1, 0, 0);
}

void Sol_Render_DrawSkybox()
{
    VkCommandBuffer cmd = Command_Buffer_Get();
    Sol_Render_Bind_Pipeline(cmd, PIPE_SKYBOX);
    vkCmdDraw(cmd, 3, 1, 0, 0);
}

void Sol_Render_DrawRects(const RectSSBO *rects, uint32_t count, uint32_t offset)
{
    VkCommandBuffer cmd = Command_Buffer_Get();
    RectSSBO *rect_gpu  = Sol_GetDescriptorMapping(DESC_RECT_SSBO);

    memcpy(rect_gpu + offset, rects, sizeof(RectSSBO) * count);
    Sol_Render_Bind_Pipeline(cmd, PIPE_RECT);
    vkCmdDraw(cmd, 6, count, 0, offset);
}

void Sol_Render_DrawFonts(const FontSSBO *fonts, uint32_t count, uint32_t offset)
{
    VkCommandBuffer cmd = Command_Buffer_Get();
    FontSSBO *font_gpu  = Sol_GetDescriptorMapping(DESC_FONT_SSBO);

    memcpy(font_gpu + offset, fonts, sizeof(FontSSBO) * count);
    Sol_Render_Bind_Pipeline(cmd, PIPE_TEXT);
    vkCmdDraw(cmd, 6, count, 0, offset);
}

void Flush_Quads()
{
    QuadSSBO *gpu       = Sol_GetDescriptorMapping(DESC_QUAD_SSBO);
    VkCommandBuffer cmd = Command_Buffer_Get();
    u32 currentOffset   = 0;

    for (int pipe = PIPE_QUAD_START; pipe < PIPE_QUAD_END; pipe++)
    {
        QuadQueue *q = &quadQueues[pipe - PIPE_QUAD_START];
        u32 count    = q->count;
        if (count > 0 && currentOffset + count < MAX_QUAD_INSTANCES)
        {
            memcpy(gpu + currentOffset, q->instances, sizeof(QuadSSBO) * count);
            Sol_Render_Bind_Pipeline(cmd, pipe);
            vkCmdDraw(cmd, 6, count, 0, currentOffset);

            currentOffset += count;
            q->count = 0;
        }
    }
}

void Flush_Ribbons()
{
    RibbonSegSSBO *gpu  = Sol_GetDescriptorMapping(DESC_RIBBON_SSBO);
    VkCommandBuffer cmd = Command_Buffer_Get();
    u32 currentOffset   = 0;

    for (int pipe = PIPE_RIBBON_START; pipe < PIPE_RIBBON_END; pipe++)
    {
        RibbonQueue *q = &ribbonQueues[pipe - PIPE_RIBBON_START];
        u32 count      = q->count;
        if (count > 0)
        {
            memcpy(gpu + currentOffset, q->instances, sizeof(RibbonSegSSBO) * count);
            Sol_Render_Bind_Pipeline(cmd, pipe);
            vkCmdDraw(cmd, 6, count, 0, currentOffset);
            currentOffset += count;
            q->count = 0;
        }
    }
}

void Flush_Spheres(void)
{

    SphereSSBO *gpu     = Sol_GetDescriptorMapping(DESC_SPHERE_SSBO);
    VkCommandBuffer cmd = Command_Buffer_Get();
    u32 currentOffset   = 0;

    for (int pipe = PIPE_SPHERE_START; pipe < PIPE_SPHERE_END; pipe++)
    {
        SphereQueue *q = &sphereQueues[pipe - PIPE_SPHERE_START];
        u32 count      = q->count;
        if (count > 0 && currentOffset + count < MAX_QUAD_INSTANCES)
        {
            memcpy(gpu + currentOffset, q->instances, sizeof(SphereSSBO) * count);
            Sol_Render_Bind_Pipeline(cmd, pipe);
            vkCmdDraw(cmd, 6, count, 0, currentOffset);

            currentOffset += count;
            q->count = 0;
        }
    }
}

void Flush_Models(void)
{
    // Always reset the frame allocation tracker to 0 at the start of flushing
    u32 model_que_offset = 0;

    // Early exit only if both queues are empty
    if (modelQueue.count == 0 && modelQueueSkinning.count == 0)
        return;

    ModelSSBO *modelGpu = Sol_GetDescriptorMapping(DESC_MODEL_SSBO);

    // ==========================================
    // 1. STATIC MODELS PASS
    // ==========================================
    if (modelQueue.count > 0)
    {
        // Count per handle
        uint32_t counts[MODELKIND_COUNT] = {0};
        for (int i = 0; i < modelQueue.count; i++)
            counts[modelQueue.handles[i]]++;

        // Prefix sum
        uint32_t offsets[MODELKIND_COUNT] = {0};
        for (int i = 1; i < MODELKIND_COUNT; i++)
            offsets[i] = offsets[i - 1] + counts[i - 1];

        // Write sorted into SSBO
        uint32_t cursors[MODELKIND_COUNT];
        memcpy(cursors, offsets, sizeof(offsets));

        for (int i = 0; i < modelQueue.count; i++)
        {
            ModelKind h = modelQueue.handles[i];
            // Since model_que_offset is 0 here, we map straight to the buffer start
            modelGpu[cursors[h]] = modelQueue.instances[i];
            cursors[h]++;
        }

        // Dispatch commands
        for (int h = 0; h < MODELKIND_COUNT; h++)
        {
            if (counts[h] > 0)
            {
                Sol_Render_DrawModels(h, counts[h], offsets[h]);
            }
        }

        // Shift forward by static model footprint
        model_que_offset += modelQueue.count;
        modelQueue.count = 0;
    }

    // ==========================================
    // 2. SKINNED MODELS PASS
    // ==========================================
    if (modelQueueSkinning.count > 0)
    {
        SolPose *boneGpu = Sol_GetDescriptorMapping(DESC_SKINNING_SSBO);

        // Count per handle
        uint32_t counts[MODELKIND_COUNT] = {0};
        for (int i = 0; i < modelQueueSkinning.count; i++)
            counts[modelQueueSkinning.handles[i]]++;

        // Prefix sum (Local to skinning allocation space)
        uint32_t offsets[MODELKIND_COUNT] = {0};
        for (int i = 1; i < MODELKIND_COUNT; i++)
            offsets[i] = offsets[i - 1] + counts[i - 1];

        uint32_t cursors[MODELKIND_COUNT];
        memcpy(cursors, offsets, sizeof(offsets));

        for (int i = 0; i < modelQueueSkinning.count; i++)
        {
            ModelKind h = modelQueueSkinning.handles[i];

            // GLOBAL INDEX = Current Queue Offset + Local Sorted Bucket Index
            uint32_t globalIdx = model_que_offset + cursors[h];

            // Write both model params and transformations to mirrored index offsets
            modelGpu[globalIdx] = modelQueueSkinning.instances[i];
            if (modelQueueSkinning.bones[i])
                boneGpu[globalIdx] = *modelQueueSkinning.bones[i];

            cursors[h]++;
        }

        // Dispatch commands
        for (int h = 0; h < MODELKIND_COUNT; h++)
        {
            if (counts[h] > 0)
            {
                // Push draw call offset forward into the buffer using model_que_offset
                Sol_Render_DrawModelsSkinned(h, counts[h], model_que_offset + offsets[h]);
            }
        }

        // Clean up allocation pointers
        model_que_offset += modelQueueSkinning.count;
        modelQueueSkinning.count = 0;
    }
    Flush_ModelsTransparent(&model_que_offset);
}

void Flush_ModelsTransparent(u32 *model_que_offset)
{
    int count = modelQueueTransparent.count;
    if (count == 0)
        return;

    ModelSSBO *ssbo = Sol_GetDescriptorMapping(DESC_MODEL_SSBO);

    uint32_t counts[MODELKIND_COUNT] = {0};
    for (int i = 0; i < count; i++)
        counts[modelQueueTransparent.handles[i]]++;

    uint32_t offsets[MODELKIND_COUNT] = {0};
    for (int i = 1; i < MODELKIND_COUNT; i++)
        offsets[i] = offsets[i - 1] + counts[i - 1];

    uint32_t cursors[MODELKIND_COUNT];
    memcpy(cursors, offsets, sizeof(offsets));

    for (int i = 0; i < count; i++)
    {
        ModelKind h        = modelQueueTransparent.handles[i];
        uint32_t globalIdx = *model_que_offset + cursors[h];
        ssbo[globalIdx]    = modelQueueTransparent.instances[i];
        cursors[h]++;
    }

    for (int h = 0; h < MODELKIND_COUNT; h++)
    {
        if (counts[h] > 0)
        {
            Sol_Render_DrawModelsTransparent((ModelKind)h, counts[h], *model_que_offset + offsets[h]);
        }
    }

    *model_que_offset += count;
    modelQueueTransparent.count = 0;
}
