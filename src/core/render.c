/*
 * File: render.c
 * Author: Josh Massarella
 * GitHub: https://github.com/Krazay17
 * Created: 2026-06-10
 *
 */
#include "render.h"
#include "sol_core.h"
#include "sol_math.h"
#include "image.h"
#include "model.h"
#include "string.h"

SolView g_solView = {
    .pos      = {0.0f, 0.0f, -5.0f},
    .dir      = {0.0f, 0.0f, 1.0f},
    .target   = {0.0f, 0.0f, 0.0f},
    .up       = {0.0f, 1.0f, 0.0f},
    .fov      = 60.0f,
    .nearClip = 0.2f,
    .farClip  = 2500.0f,
};

ModelQueue modelQueue;
ModelQueue modelQueueTransparent;
ModelQueueSkinned modelQueueSkinning;
// ModelQueue modelQueues[PIPE_MODEL_COUNT];

RectQueue rectQueue[UILAYER_COUNT];
FontQueue font2dQueue[UILAYER_COUNT];

QuadQueue quadQueues[PIPE_QUAD_COUNT];
SphereQueue sphereQueues[PIPE_SPHERE_COUNT];
RibbonQueue ribbonQueues[PIPE_RIBBON_COUNT];

int Sol_Render_Init()
{
    // for (int i = 0; i < PIPE_SPHERE_COUNT; i++)
    // {
    //     solb_init(sphereQueues[i].instances, 128);
    // }
    // for (int i = 0; i < PIPE_QUAD_COUNT; i++)
    // {
    //     solb_init(quadQueues[i].instances, 128);
    // }
    // for (int i = 0; i < PIPE_RIBBON_COUNT; i++)
    // {
    //     solb_init(ribbonQueues[i].instances, 128);
    // }
    // solb_init(modelQueues[0].instances, 128);
    // solb_init(modelQueues[0].handles, 128);
    return 0;
}

static void Flush_View()
{
    g_solView.view = glms_lookat(g_solView.pos, g_solView.target, g_solView.up);

    g_solView.proj =
        glms_perspective(glm_rad(g_solView.fov), Sol_Render_GetAspect(), g_solView.nearClip, g_solView.farClip);

    g_solView.viewProj = glms_mat4_mul(g_solView.proj, g_solView.view);
    g_solView.right    = glms_vec3_cross(g_solView.dir, WORLD_UP);

    SceneUBO *ubo       = Sol_Render_GetNext_Scene();
    ubo->view           = g_solView.view;
    ubo->proj           = g_solView.proj;
    ubo->viewProjection = g_solView.viewProj;
    ubo->cameraPos      = (vec4s){g_solView.pos.x, g_solView.pos.y, g_solView.pos.z, 1.0f};
    ubo->sun            = (vec4s){0.0f, 1.0f, 0.4f, 0.3f};
    ubo->aspect         = solState.aspectRatio;
}

void Sol_Render_Resize(uint32_t width, uint32_t height)
{
    if (width == 0 || height == 0)
        return;
    Sol_Render_SetOrtho(width, height);
    Remake_Swapchain(width, height);
}

void Sol_Render_Flush3D(void)
{
    Flush_View();
    Flush_Models();
    Flush_Spheres();
    Flush_Quads();
    Flush_Ribbons();
}

void Sol_Render_Flush2D(void)
{
    u32 rect_offset = 0;
    u32 font_offset = 0;

    // RectSSBO *rect_gpu  = Sol_GetDescriptorMapping(DESC_RECT_SSBO);
    FontSSBO *font_gpu = Sol_GetDescriptorMapping(DESC_FONT_SSBO);
    // VkCommandBuffer cmd = Command_Buffer_Get();

    for (int layer = 0; layer < UILAYER_COUNT; layer++)
    {
        // Rect Pass
        u32 r_count = rectQueue[layer].count;
        if (r_count > 0)
        {
            Sol_Render_DrawRects(rectQueue[layer].instances, r_count, rect_offset);

            // Pointer arithmetic advances destination by (rect_offset * sizeof(RectSSBO)) bytes
            // memcpy(rect_gpu + rect_offset, rectQueue[layer].instances, sizeof(RectSSBO) * r_count);

            // Sol_Render_Bind_Pipeline(cmd, PIPE_RECT);
            // vkCmdDraw(cmd, 6, r_count, 0, rect_offset);

            rect_offset += r_count;
            rectQueue[layer].count = 0;
        }

        // Font Pass
        u32 f_count = font2dQueue[layer].count;
        if (f_count > 0)
        {
            Sol_Render_DrawFonts(font2dQueue[layer].instances, f_count, font_offset);

            // Pointer arithmetic advances destination by (font_offset * sizeof(FontSSBO)) bytes
            // memcpy(font_gpu + font_offset, font2dQueue[layer].instances, sizeof(FontSSBO) * f_count);

            // Sol_Render_Bind_Pipeline(cmd, PIPE_TEXT);
            // vkCmdDraw(cmd, 6, f_count, 0, font_offset);

            font_offset += f_count;
            font2dQueue[layer].count = 0;
        }
    }
}

void Sol_Render_CheckGpuUploads()
{
    for (int i = 0; i < next_free_texture_idx; i++)
    {
        SolTexture *texture = &loaded_images[i];
        if (texture->needsGpuUpload)
        {
            Sol_Render_UploadImage(texture->width, texture->height, texture->pixels, i, texture->unorm);
            texture->needsGpuUpload = false;
        }
    }
    for (int i = 0; i < MODELKIND_COUNT; i++)
    {
        SolModelData *model = &loaded_models[i];
        if (model->needsGpuUpload)
        {
            printf("Upload Model %d of %d\n", i, MODELKIND_COUNT);
            Sol_Render_UploadModel(model, i);
            model->needsGpuUpload = false;
        }
    }
}

void Sol_Render_PushText3D(const char *str, Text3DDesc desc)
{
    if (!str || str[0] == '\0')
        return;
    if (desc.size <= 0.0f)
        return;

    SolFont *font      = &loaded_fonts[desc.font];
    SolTextureId atlas = font->textureId;

    float scale = desc.size / font->fontSize;

    // Use the 3D-specific measurement function
    float totalWidth = Sol_MeasureText3D(str, desc.size, desc.font);

    vec3s right = (vec3s){{1.0f, 0.0f, 0.0f}};
    vec3s up    = (vec3s){{0.0f, 1.0f, 0.0f}};
    if (desc.billboard)
    {
        right = g_solView.right;
    }

    float cursorX = -totalWidth * 0.5f;

    for (const char *c = str; *c; c++)
    {
        unsigned char ch = (unsigned char)*c;
        if (ch >= 128)
            continue;

        if (ch == ' ')
        {
            cursorX += font->glyph[' '].xadvance * scale;
            continue;
        }

        SolGlyph *g = &font->glyph[ch];
        if (g->uw == 0.0f)
        {
            cursorX += g->xadvance * scale;
            continue;
        }

        float gw = (g->xright - g->xoffset) * scale;
        float gh = (g->ytop - g->yoffset) * scale;

        float cx = cursorX + (g->xoffset + g->xright) * 0.5f * scale;
        float cy = (g->yoffset + g->ytop) * 0.5f * scale;

        vec3s glyphPos;
        if (desc.billboard)
        {
            glyphPos = vecAdd(desc.pos, vecAdd(vecSca(right, cx), vecSca(up, cy)));
        }
        else
        {
            vec3s local = {{cx, cy, 0.0f}};
            vec3s rotated;
            glm_quat_rotatev(desc.rotation.raw, local.raw, rotated.raw);
            glyphPos = vecAdd(desc.pos, rotated);
        }

        float halfWidth  = gw * 0.5f;
        float halfHeight = gh * 0.5f;

        PipelineId pipe = desc.inFront ? PIPE_TEXT_3D_FRONT : PIPE_TEXT_3D;

        // --- OUTLINE PASS ---
        QuadSSBO *q = Sol_Render_GetNextQuad(pipe);
        if (!q)
            break;
        q->pos       = (vec4s){{glyphPos.x, glyphPos.y, glyphPos.z, 1.0f}};
        q->rot       = desc.billboard ? (vec4s){{0, 0, 0, 0}}
                                      : (vec4s){{desc.rotation.x, desc.rotation.y, desc.rotation.z, desc.rotation.w}};
        q->color     = (vec4s){0, 0, 0, 1.0f};
        q->uv        = (vec4s){{g->uw, g->vh, g->u, 1.0f - g->v - g->vh}};
        q->rect      = (vec4s){0, 0, gw * 1.1f, gh * 1.1f};
        q->type      = desc.billboard ? QUADTYPE_FACECAM : QUADTYPE_QUAT;
        q->textureId = atlas;
        q->flags     = 0;

        // --- MAIN TEXT PASS ---
        q = Sol_Render_GetNextQuad(pipe);
        if (!q)
            break;
        q->pos       = (vec4s){{glyphPos.x, glyphPos.y, glyphPos.z, 1.0f}};
        q->rot       = desc.billboard ? (vec4s){{0, 0, 0, 0}}
                                      : (vec4s){{desc.rotation.x, desc.rotation.y, desc.rotation.z, desc.rotation.w}};
        q->color     = desc.color;
        q->uv        = (vec4s){{g->uw, g->vh, g->u, 1.0f - g->v - g->vh}};
        q->rect      = (vec4s){0, 0, gw, gh};
        q->type      = desc.billboard ? QUADTYPE_FACECAM : QUADTYPE_QUAT;
        q->textureId = atlas;
        q->flags     = 0;

        cursorX += g->xadvance * scale;
    }
}

void Sol_Render_PushText2D(const char *str, Text2DDesc desc)
{
    if (!str || str[0] == '\0')
        return;
    if (desc.size <= 0.0f)
        return;

    SolFont *font     = &loaded_fonts[desc.kind];
    float text_length = Sol_MeasureText(str, desc.size, desc.kind);
    float cursorX     = desc.x;

    // For 2D pixels, baseSize scaling uses the standard 32.0f atlas baseline ratio
    float baseSize = desc.size / 32.0f;
    float pad      = 0.2f * baseSize * (224.0f / 32.0f);

    for (const char *c = str; *c; c++)
    {
        unsigned char ch = (unsigned char)*c;
        if (ch >= 128)
            continue;

        if (ch == ' ')
        {
            cursorX += font->glyph[' '].xadvance * desc.size;
            continue;
        }

        SolGlyph *g = &font->glyph[ch];
        if (g->uw == 0.0f)
            continue;

        FontSSBO *ssbo = Sol_Render_GetNext_Font(desc.layer);
        if (!ssbo)
            break;

        ssbo->pos   = (vec4s){{
            desc.center ? (cursorX + g->xoffset * desc.size - pad - text_length * 0.5f)
                        : (cursorX + g->xoffset * desc.size - pad),
            desc.center ? (desc.y - g->ytop * desc.size * 0.5f - pad) : (desc.y - g->ytop * desc.size - pad),
            g->uw * 224.0f * baseSize + pad * 2.0f,
            g->vh * 224.0f * baseSize + pad * 2.0f,
        }};
        ssbo->color = desc.color;
        ssbo->uv    = (vec4s){{
            g->u,
            1.0f - g->v - g->vh,
            g->uw,
            g->vh,
        }};

        ssbo->outline = desc.outline;

        cursorX += g->xadvance * desc.size;
    }
}