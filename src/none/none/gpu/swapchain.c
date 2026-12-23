#ifdef LDG_GPU_VULKAN

#include <vulkan/vulkan.h>

#include "state.h"

#define LDG_GPU_SURFACE_FMT_MAX 16

static uint32_t swapchain_depth_create(ldg_gpu_ctx_t *ctx, ldg_gpu_swapchain_entry_t *sc, VkDevice dev)
{
    VkImageCreateInfo img_info = { .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
    VkMemoryRequirements mem_reqs = { 0 };
    VkMemoryAllocateInfo mem_alloc = { .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
    VkImageViewCreateInfo view_info = { .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO };
    VkImage depth_img = VK_NULL_HANDLE;
    VkDeviceMemory depth_mem = VK_NULL_HANDLE;
    VkImageView depth_view = VK_NULL_HANDLE;
    VkFormat depth_vk = VK_FORMAT_UNDEFINED;

    depth_vk = (VkFormat)ldg_gpu_fmt_to_vk(sc->depth_fmt);
    if (LDG_UNLIKELY(depth_vk == VK_FORMAT_UNDEFINED)) { return LDG_ERR_GPU_FMT_UNSUPPORTED; }

    img_info.imageType = VK_IMAGE_TYPE_2D;
    img_info.format = depth_vk;
    img_info.extent.width = sc->width;
    img_info.extent.height = sc->height;
    img_info.extent.depth = 1;
    img_info.mipLevels = 1;
    img_info.arrayLayers = 1;
    img_info.samples = VK_SAMPLE_COUNT_1_BIT;
    img_info.tiling = VK_IMAGE_TILING_OPTIMAL;
    img_info.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    img_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    img_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

    if (LDG_UNLIKELY(vkCreateImage(dev, &img_info, 0x0, &depth_img) != VK_SUCCESS)) { return LDG_ERR_GPU_DEPTH_CREATE; }

    vkGetImageMemoryRequirements(dev, depth_img, &mem_reqs);
    mem_alloc.allocationSize = mem_reqs.size;
    mem_alloc.memoryTypeIndex = ctx->dev_local_type_idx;

    if (LDG_UNLIKELY(vkAllocateMemory(dev, &mem_alloc, 0x0, &depth_mem) != VK_SUCCESS))
    {
        vkDestroyImage(dev, depth_img, 0x0);
        return LDG_ERR_GPU_DEPTH_CREATE;
    }

    if (LDG_UNLIKELY(vkBindImageMemory(dev, depth_img, depth_mem, 0) != VK_SUCCESS))
    {
        vkFreeMemory(dev, depth_mem, 0x0);
        vkDestroyImage(dev, depth_img, 0x0);
        return LDG_ERR_GPU_DEPTH_CREATE;
    }

    view_info.image = depth_img;
    view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
    view_info.format = depth_vk;
    view_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
    view_info.subresourceRange.baseMipLevel = 0;
    view_info.subresourceRange.levelCount = 1;
    view_info.subresourceRange.baseArrayLayer = 0;
    view_info.subresourceRange.layerCount = 1;

    if (LDG_UNLIKELY(vkCreateImageView(dev, &view_info, 0x0, &depth_view) != VK_SUCCESS))
    {
        vkFreeMemory(dev, depth_mem, 0x0);
        vkDestroyImage(dev, depth_img, 0x0);
        return LDG_ERR_GPU_DEPTH_CREATE;
    }

    sc->depth_img = (void *)depth_img;
    sc->depth_mem = (void *)depth_mem;
    sc->depth_img_view = (void *)depth_view;
    return LDG_ERR_AOK;
}

static uint32_t swapchain_depth_destroy(ldg_gpu_swapchain_entry_t *sc, VkDevice dev)
{
    if (LDG_UNLIKELY(!sc)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (sc->depth_img_view)
    {
        vkDestroyImageView(dev, (VkImageView)sc->depth_img_view, 0x0);
        sc->depth_img_view = 0x0;
    }

    if (sc->depth_img)
    {
        vkDestroyImage(dev, (VkImage)sc->depth_img, 0x0);
        sc->depth_img = 0x0;
    }

    if (sc->depth_mem)
    {
        vkFreeMemory(dev, (VkDeviceMemory)sc->depth_mem, 0x0);
        sc->depth_mem = 0x0;
    }

    return LDG_ERR_AOK;
}

static uint32_t swapchain_fbos_destroy(ldg_gpu_swapchain_entry_t *sc, VkDevice dev)
{
    uint32_t idx = 0;

    if (LDG_UNLIKELY(!sc)) { return LDG_ERR_FUNC_ARG_NULL; }

    for (idx = 0; idx < sc->img_cunt && idx < LDG_GPU_SWAPCHAIN_IMG_MAX; idx++) { if (sc->imgs[idx].fbo)
        {
            vkDestroyFramebuffer(dev, (VkFramebuffer)sc->imgs[idx].fbo, 0x0);
            sc->imgs[idx].fbo = 0x0;
        }
    }
    sc->cached_renderpass_id = UINT32_MAX;
    return LDG_ERR_AOK;
}

static uint32_t swapchain_img_views_destroy(ldg_gpu_swapchain_entry_t *sc, VkDevice dev)
{
    uint32_t idx = 0;

    if (LDG_UNLIKELY(!sc)) { return LDG_ERR_FUNC_ARG_NULL; }

    for (idx = 0; idx < sc->img_cunt && idx < LDG_GPU_SWAPCHAIN_IMG_MAX; idx++) { if (sc->imgs[idx].img_view)
        {
            vkDestroyImageView(dev, (VkImageView)sc->imgs[idx].img_view, 0x0);
            sc->imgs[idx].img_view = 0x0;
        }
    }

    return LDG_ERR_AOK;
}

static uint32_t swapchain_img_views_create(ldg_gpu_swapchain_entry_t *sc, VkDevice dev, VkSwapchainKHR vk_sc)
{
    VkImage imgs[LDG_GPU_SWAPCHAIN_IMG_MAX] = { 0 };
    VkImageViewCreateInfo view_info = { .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO };
    uint32_t img_cunt = LDG_GPU_SWAPCHAIN_IMG_MAX;
    VkFormat color_vk = VK_FORMAT_UNDEFINED;
    uint32_t idx = 0;

    if (LDG_UNLIKELY(vkGetSwapchainImagesKHR(dev, vk_sc, &img_cunt, imgs) != VK_SUCCESS)) { return LDG_ERR_GPU_SWAPCHAIN_CREATE; }

    if (img_cunt > LDG_GPU_SWAPCHAIN_IMG_MAX) { img_cunt = LDG_GPU_SWAPCHAIN_IMG_MAX; }

    sc->img_cunt = img_cunt;
    color_vk = (VkFormat)ldg_gpu_fmt_to_vk(sc->color_fmt);

    for (idx = 0; idx < img_cunt; idx++)
    {
        view_info = (VkImageViewCreateInfo) { .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO };
        view_info.image = imgs[idx];
        view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
        view_info.format = color_vk;
        view_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        view_info.subresourceRange.baseMipLevel = 0;
        view_info.subresourceRange.levelCount = 1;
        view_info.subresourceRange.baseArrayLayer = 0;
        view_info.subresourceRange.layerCount = 1;

        if (LDG_UNLIKELY(vkCreateImageView(dev, &view_info, 0x0, (VkImageView *)&sc->imgs[idx].img_view) != VK_SUCCESS)) { return LDG_ERR_GPU_SWAPCHAIN_CREATE; }
    }

    return LDG_ERR_AOK;
}

static uint32_t swapchain_sync_create(ldg_gpu_ctx_t *ctx, ldg_gpu_swapchain_entry_t *sc, VkDevice dev)
{
    VkSemaphoreCreateInfo sem_info = { .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
    VkFenceCreateInfo fence_info = { .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
    VkCommandBufferAllocateInfo cmd_alloc = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
    uint32_t idx = 0;
    fence_info.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    cmd_alloc.commandPool = (VkCommandPool)ctx->cmd_pool;
    cmd_alloc.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cmd_alloc.commandBufferCount = 1;

    for (idx = 0; idx < LDG_GPU_FRAME_IN_FLIGHT; idx++)
    {
        if (LDG_UNLIKELY(vkCreateSemaphore(dev, &sem_info, 0x0, (VkSemaphore *)&sc->frame_sync[idx].img_avail_sem) != VK_SUCCESS)) { return LDG_ERR_GPU_SWAPCHAIN_CREATE; }

        if (LDG_UNLIKELY(vkCreateSemaphore(dev, &sem_info, 0x0, (VkSemaphore *)&sc->frame_sync[idx].render_finished_sem) != VK_SUCCESS)) { return LDG_ERR_GPU_SWAPCHAIN_CREATE; }

        if (LDG_UNLIKELY(vkCreateFence(dev, &fence_info, 0x0, (VkFence *)&sc->frame_sync[idx].in_flight_fence) != VK_SUCCESS)) { return LDG_ERR_GPU_SWAPCHAIN_CREATE; }

        if (LDG_UNLIKELY(vkAllocateCommandBuffers(dev, &cmd_alloc, (VkCommandBuffer *)&sc->frame_sync[idx].cmd_buff) != VK_SUCCESS)) { return LDG_ERR_GPU_SWAPCHAIN_CREATE; }
    }

    return LDG_ERR_AOK;
}

LDG_EXPORT uint32_t ldg_gpu_swapchain_create(void *vk, const ldg_gpu_swapchain_desc_t *desc, ldg_gpu_swapchain_t *out)
{
    ldg_gpu_ctx_t *ctx = (ldg_gpu_ctx_t *)vk;
    VkSurfaceCapabilitiesKHR caps = { 0 };
    VkSwapchainCreateInfoKHR sc_info = { .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR };
    VkSwapchainKHR vk_sc = VK_NULL_HANDLE;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkSurfaceFormatKHR surf_fmts[LDG_GPU_SURFACE_FMT_MAX] = { { .format = VK_FORMAT_UNDEFINED } };
    VkDevice dev = VK_NULL_HANDLE;
    VkPhysicalDevice phys = VK_NULL_HANDLE;
    VkBool32 present_supported = VK_FALSE;
    uint32_t fmt_cunt = LDG_GPU_SURFACE_FMT_MAX;
    uint32_t slot = UINT32_MAX;
    uint32_t chosen_fmt = LDG_GPU_FMT_UNDEFINED;
    VkFormat chosen_vk_fmt = VK_FORMAT_UNDEFINED;
    VkColorSpaceKHR chosen_color_space = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    uint32_t img_cunt = 0;
    uint32_t ret = 0;
    uint32_t idx = 0;

    if (LDG_UNLIKELY(!ctx)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!desc)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = (ldg_gpu_swapchain_t)LDG_STRUCT_ZERO_INIT;

    if (LDG_UNLIKELY(ctx->is_init != LDG_TRUTH_TRUE)) { return LDG_ERR_GPU_NOT_INIT; }

    if (LDG_UNLIKELY(ctx->has_swapchain_ext != LDG_TRUTH_TRUE)) { return LDG_ERR_GPU_QUEUE_NOT_FOUND; }

    if (LDG_UNLIKELY(desc->surface_id >= LDG_GPU_SURFACE_MAX || !ctx->surfaces[desc->surface_id].in_use)) { return LDG_ERR_GPU_SURFACE_NOT_FOUND; }

    dev = (VkDevice)ctx->dev;
    phys = (VkPhysicalDevice)ctx->phys_dev;
    surface = (VkSurfaceKHR)ctx->surfaces[desc->surface_id].vk_surface;

    ret = ldg_mut_lock(&ctx->mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(vkGetPhysicalDeviceSurfaceSupportKHR(phys, ctx->gfx_queue_family_idx, surface, &present_supported) != VK_SUCCESS))
    {
        LDG_GPU_UNLOCK_OR_WARN(ctx);
        return LDG_ERR_GPU_SWAPCHAIN_CREATE;
    }

    if (LDG_UNLIKELY(!present_supported))
    {
        LDG_GPU_UNLOCK_OR_WARN(ctx);
        return LDG_ERR_GPU_SWAPCHAIN_CREATE;
    }

    for (idx = 0; idx < LDG_GPU_SWAPCHAIN_MAX; idx++) { if (!ctx->swapchains[idx].in_use)
        {
            slot = idx;
            break;
        }
    }

    if (LDG_UNLIKELY(slot == UINT32_MAX))
    {
        LDG_GPU_UNLOCK_OR_WARN(ctx);
        return LDG_ERR_GPU_SWAPCHAIN_FULL;
    }

    if (LDG_UNLIKELY(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(phys, surface, &caps) != VK_SUCCESS))
    {
        LDG_GPU_UNLOCK_OR_WARN(ctx);
        return LDG_ERR_GPU_SWAPCHAIN_CREATE;
    }

    if (LDG_UNLIKELY(vkGetPhysicalDeviceSurfaceFormatsKHR(phys, surface, &fmt_cunt, surf_fmts) != VK_SUCCESS))
    {
        LDG_GPU_UNLOCK_OR_WARN(ctx);
        return LDG_ERR_GPU_SWAPCHAIN_CREATE;
    }

    chosen_vk_fmt = surf_fmts[0].format;
    chosen_color_space = surf_fmts[0].colorSpace;
    for (idx = 0; idx < fmt_cunt; idx++) { if (surf_fmts[idx].format == VK_FORMAT_B8G8R8A8_SRGB && surf_fmts[idx].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
        {
            chosen_vk_fmt = surf_fmts[idx].format;
            chosen_color_space = surf_fmts[idx].colorSpace;
            break;
        }
    }
    chosen_fmt = ldg_gpu_vk_to_fmt((uint32_t)chosen_vk_fmt);

    img_cunt = desc->preferred_img_cunt;
    if (img_cunt < caps.minImageCount) { img_cunt = caps.minImageCount; }

    if (caps.maxImageCount > 0 && img_cunt > caps.maxImageCount) { img_cunt = caps.maxImageCount; }

    if (img_cunt > LDG_GPU_SWAPCHAIN_IMG_MAX) { img_cunt = LDG_GPU_SWAPCHAIN_IMG_MAX; }

    sc_info.surface = surface;
    sc_info.minImageCount = img_cunt;
    sc_info.imageFormat = chosen_vk_fmt;
    sc_info.imageColorSpace = chosen_color_space;
    sc_info.imageExtent.width = desc->width;
    sc_info.imageExtent.height = desc->height;
    sc_info.imageArrayLayers = 1;
    sc_info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    sc_info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    sc_info.preTransform = caps.currentTransform;
    sc_info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    sc_info.presentMode = (desc->present_mode == LDG_GPU_PRESENT_MAILBOX) ? VK_PRESENT_MODE_MAILBOX_KHR : VK_PRESENT_MODE_FIFO_KHR;
    sc_info.clipped = VK_TRUE;

    if (LDG_UNLIKELY(vkCreateSwapchainKHR(dev, &sc_info, 0x0, &vk_sc) != VK_SUCCESS))
    {
        LDG_GPU_UNLOCK_OR_WARN(ctx);
        return LDG_ERR_GPU_SWAPCHAIN_CREATE;
    }

    ctx->swapchains[slot] = (ldg_gpu_swapchain_entry_t)LDG_STRUCT_ZERO_INIT;
    ctx->swapchains[slot].vk_swapchain = (void *)vk_sc;
    ctx->swapchains[slot].surface_id = desc->surface_id;
    ctx->swapchains[slot].width = desc->width;
    ctx->swapchains[slot].height = desc->height;
    ctx->swapchains[slot].color_fmt = chosen_fmt;
    ctx->swapchains[slot].depth_fmt = desc->depth_fmt;
    ctx->swapchains[slot].present_mode = desc->present_mode;
    ctx->swapchains[slot].cached_renderpass_id = UINT32_MAX;
    ctx->swapchains[slot].curr_frame_idx = 0;
    ctx->swapchains[slot].in_use = 1;

    ret = swapchain_img_views_create(&ctx->swapchains[slot], dev, vk_sc);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        vkDestroySwapchainKHR(dev, vk_sc, 0x0);
        ctx->swapchains[slot] = (ldg_gpu_swapchain_entry_t)LDG_STRUCT_ZERO_INIT;

        LDG_GPU_UNLOCK_OR_WARN(ctx);
        return ret;
    }

    if (desc->depth_fmt != LDG_GPU_FMT_UNDEFINED)
    {
        ret = swapchain_depth_create(ctx, &ctx->swapchains[slot], dev);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
        {
            if (LDG_UNLIKELY(swapchain_img_views_destroy(&ctx->swapchains[slot], dev) != LDG_ERR_AOK)) { LDG_ERRLOG_WARN("image views destroy failed"); }

            vkDestroySwapchainKHR(dev, vk_sc, 0x0);
            ctx->swapchains[slot] = (ldg_gpu_swapchain_entry_t)LDG_STRUCT_ZERO_INIT;

            LDG_GPU_UNLOCK_OR_WARN(ctx);
            return ret;
        }
    }

    ret = swapchain_sync_create(ctx, &ctx->swapchains[slot], dev);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        if (LDG_UNLIKELY(swapchain_depth_destroy(&ctx->swapchains[slot], dev) != LDG_ERR_AOK)) { LDG_ERRLOG_WARN("depth destroy failed"); }

        if (LDG_UNLIKELY(swapchain_img_views_destroy(&ctx->swapchains[slot], dev) != LDG_ERR_AOK)) { LDG_ERRLOG_WARN("image views destroy failed"); }

        vkDestroySwapchainKHR(dev, vk_sc, 0x0);
        ctx->swapchains[slot] = (ldg_gpu_swapchain_entry_t)LDG_STRUCT_ZERO_INIT;

        LDG_GPU_UNLOCK_OR_WARN(ctx);
        return ret;
    }

    out->id = slot;
    out->img_cunt = ctx->swapchains[slot].img_cunt;
    out->width = desc->width;
    out->height = desc->height;

    return ldg_mut_unlock(&ctx->mut);
}

LDG_EXPORT uint32_t ldg_gpu_swapchain_destroy(void *vk, uint32_t swapchain_id)
{
    ldg_gpu_ctx_t *ctx = (ldg_gpu_ctx_t *)vk;
    VkDevice dev = VK_NULL_HANDLE;
    ldg_gpu_swapchain_entry_t *sc = 0x0;
    uint32_t ret = 0;
    uint32_t idx = 0;

    if (LDG_UNLIKELY(!ctx)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(ctx->is_init != LDG_TRUTH_TRUE)) { return LDG_ERR_GPU_NOT_INIT; }

    if (LDG_UNLIKELY(swapchain_id >= LDG_GPU_SWAPCHAIN_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    dev = (VkDevice)ctx->dev;
    ret = ldg_mut_lock(&ctx->mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    sc = &ctx->swapchains[swapchain_id];
    if (LDG_UNLIKELY(!sc->in_use))
    {
        LDG_GPU_UNLOCK_OR_WARN(ctx);
        return LDG_ERR_GPU_SWAPCHAIN_NOT_FOUND;
    }

    if (LDG_UNLIKELY(vkDeviceWaitIdle(dev) != VK_SUCCESS))
    {
        LDG_GPU_UNLOCK_OR_WARN(ctx);
        return LDG_ERR_GPU_SWAPCHAIN_NOT_FOUND;
    }

    for (idx = 0; idx < LDG_GPU_FRAME_IN_FLIGHT; idx++)
    {
        if (sc->frame_sync[idx].in_flight_fence) { vkDestroyFence(dev, (VkFence)sc->frame_sync[idx].in_flight_fence, 0x0); }

        if (sc->frame_sync[idx].img_avail_sem) { vkDestroySemaphore(dev, (VkSemaphore)sc->frame_sync[idx].img_avail_sem, 0x0); }

        if (sc->frame_sync[idx].render_finished_sem) { vkDestroySemaphore(dev, (VkSemaphore)sc->frame_sync[idx].render_finished_sem, 0x0); }

        if (sc->frame_sync[idx].cmd_buff) { vkFreeCommandBuffers(dev, (VkCommandPool)ctx->cmd_pool, 1, (VkCommandBuffer *)&sc->frame_sync[idx].cmd_buff); }
    }

    if (LDG_UNLIKELY(swapchain_fbos_destroy(sc, dev) != LDG_ERR_AOK)) { LDG_ERRLOG_WARN("framebuffers destroy failed"); }

    if (LDG_UNLIKELY(swapchain_depth_destroy(sc, dev) != LDG_ERR_AOK)) { LDG_ERRLOG_WARN("depth destroy failed"); }

    if (LDG_UNLIKELY(swapchain_img_views_destroy(sc, dev) != LDG_ERR_AOK)) { LDG_ERRLOG_WARN("image views destroy failed"); }

    if (sc->vk_swapchain) { vkDestroySwapchainKHR(dev, (VkSwapchainKHR)sc->vk_swapchain, 0x0); }

    *sc = (ldg_gpu_swapchain_entry_t)LDG_STRUCT_ZERO_INIT;

    return ldg_mut_unlock(&ctx->mut);
}

LDG_EXPORT uint32_t ldg_gpu_swapchain_recreate(void *vk, uint32_t swapchain_id, uint32_t new_w, uint32_t new_h)
{
    ldg_gpu_ctx_t *ctx = (ldg_gpu_ctx_t *)vk;
    VkSurfaceCapabilitiesKHR caps = { 0 };
    VkSwapchainCreateInfoKHR sc_info = { .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR };
    VkSwapchainKHR old_sc = VK_NULL_HANDLE;
    VkSwapchainKHR new_sc = VK_NULL_HANDLE;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkDevice dev = VK_NULL_HANDLE;
    VkPhysicalDevice phys = VK_NULL_HANDLE;
    ldg_gpu_swapchain_entry_t *sc = 0x0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!ctx)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(ctx->is_init != LDG_TRUTH_TRUE)) { return LDG_ERR_GPU_NOT_INIT; }

    if (LDG_UNLIKELY(swapchain_id >= LDG_GPU_SWAPCHAIN_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(new_w == 0 || new_h == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    dev = (VkDevice)ctx->dev;
    phys = (VkPhysicalDevice)ctx->phys_dev;
    ret = ldg_mut_lock(&ctx->mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    sc = &ctx->swapchains[swapchain_id];
    if (LDG_UNLIKELY(!sc->in_use))
    {
        LDG_GPU_UNLOCK_OR_WARN(ctx);
        return LDG_ERR_GPU_SWAPCHAIN_NOT_FOUND;
    }

    if (LDG_UNLIKELY(vkDeviceWaitIdle(dev) != VK_SUCCESS))
    {
        LDG_GPU_UNLOCK_OR_WARN(ctx);
        return LDG_ERR_GPU_SWAPCHAIN_NOT_FOUND;
    }

    if (LDG_UNLIKELY(swapchain_fbos_destroy(sc, dev) != LDG_ERR_AOK)) { LDG_ERRLOG_WARN("framebuffers destroy failed"); }

    if (LDG_UNLIKELY(swapchain_depth_destroy(sc, dev) != LDG_ERR_AOK)) { LDG_ERRLOG_WARN("depth destroy failed"); }

    if (LDG_UNLIKELY(swapchain_img_views_destroy(sc, dev) != LDG_ERR_AOK)) { LDG_ERRLOG_WARN("image views destroy failed"); }

    surface = (VkSurfaceKHR)ctx->surfaces[sc->surface_id].vk_surface;
    old_sc = (VkSwapchainKHR)sc->vk_swapchain;

    if (LDG_UNLIKELY(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(phys, surface, &caps) != VK_SUCCESS))
    {
        LDG_GPU_UNLOCK_OR_WARN(ctx);
        return LDG_ERR_GPU_SWAPCHAIN_CREATE;
    }

    sc_info.surface = surface;
    sc_info.minImageCount = sc->img_cunt;
    sc_info.imageFormat = (VkFormat)ldg_gpu_fmt_to_vk(sc->color_fmt);
    sc_info.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    sc_info.imageExtent.width = new_w;
    sc_info.imageExtent.height = new_h;
    sc_info.imageArrayLayers = 1;
    sc_info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    sc_info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    sc_info.preTransform = caps.currentTransform;
    sc_info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    sc_info.presentMode = (sc->present_mode == LDG_GPU_PRESENT_MAILBOX) ? VK_PRESENT_MODE_MAILBOX_KHR : VK_PRESENT_MODE_FIFO_KHR;
    sc_info.clipped = VK_TRUE;
    sc_info.oldSwapchain = old_sc;

    if (LDG_UNLIKELY(vkCreateSwapchainKHR(dev, &sc_info, 0x0, &new_sc) != VK_SUCCESS))
    {
        LDG_GPU_UNLOCK_OR_WARN(ctx);
        return LDG_ERR_GPU_SWAPCHAIN_CREATE;
    }

    vkDestroySwapchainKHR(dev, old_sc, 0x0);

    sc->vk_swapchain = (void *)new_sc;
    sc->width = new_w;
    sc->height = new_h;

    ret = swapchain_img_views_create(sc, dev, new_sc);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        LDG_GPU_UNLOCK_OR_WARN(ctx);
        return ret;
    }

    if (sc->depth_fmt != LDG_GPU_FMT_UNDEFINED)
    {
        ret = swapchain_depth_create(ctx, sc, dev);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
        {
            LDG_GPU_UNLOCK_OR_WARN(ctx);
            return ret;
        }
    }

    return ldg_mut_unlock(&ctx->mut);
}

LDG_EXPORT uint32_t ldg_gpu_swapchain_img_acquire(void *vk, uint32_t swapchain_id, uint32_t *img_idx)
{
    ldg_gpu_ctx_t *ctx = (ldg_gpu_ctx_t *)vk;
    VkDevice dev = VK_NULL_HANDLE;
    VkFence in_flight = VK_NULL_HANDLE;
    VkSemaphore img_avail = VK_NULL_HANDLE;
    ldg_gpu_swapchain_entry_t *sc = 0x0;
    uint32_t fidx = UINT32_MAX;
    uint32_t idx = UINT32_MAX;
    uint32_t ret = 0;
    VkResult res = VK_SUCCESS;

    if (LDG_UNLIKELY(!ctx)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!img_idx)) { return LDG_ERR_FUNC_ARG_NULL; }

    *img_idx = UINT32_MAX;

    if (LDG_UNLIKELY(ctx->is_init != LDG_TRUTH_TRUE)) { return LDG_ERR_GPU_NOT_INIT; }

    if (LDG_UNLIKELY(swapchain_id >= LDG_GPU_SWAPCHAIN_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    dev = (VkDevice)ctx->dev;
    ret = ldg_mut_lock(&ctx->mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    sc = &ctx->swapchains[swapchain_id];
    if (LDG_UNLIKELY(!sc->in_use))
    {
        LDG_GPU_UNLOCK_OR_WARN(ctx);
        return LDG_ERR_GPU_SWAPCHAIN_NOT_FOUND;
    }

    fidx = sc->curr_frame_idx;
    in_flight = (VkFence)sc->frame_sync[fidx].in_flight_fence;
    img_avail = (VkSemaphore)sc->frame_sync[fidx].img_avail_sem;

    if (LDG_UNLIKELY(vkWaitForFences(dev, 1, &in_flight, VK_TRUE, UINT64_MAX) != VK_SUCCESS))
    {
        LDG_GPU_UNLOCK_OR_WARN(ctx);
        return LDG_ERR_GPU_FENCE_TIMEOUT;
    }

    res = vkAcquireNextImageKHR(dev, (VkSwapchainKHR)sc->vk_swapchain, UINT64_MAX, img_avail, VK_NULL_HANDLE, &idx);
    if (LDG_UNLIKELY(res == VK_ERROR_OUT_OF_DATE_KHR))
    {
        LDG_GPU_UNLOCK_OR_WARN(ctx);
        return LDG_ERR_GPU_SWAPCHAIN_OUT_OF_DATE;
    }

    if (LDG_UNLIKELY(vkResetFences(dev, 1, &in_flight) != VK_SUCCESS))
    {
        LDG_GPU_UNLOCK_OR_WARN(ctx);
        return LDG_ERR_GPU_FRAME_ACQUIRE;
    }

    sc->acquired_img_idx = idx;
    *img_idx = idx;

    LDG_GPU_UNLOCK_OR_WARN(ctx);

    if (res == VK_SUBOPTIMAL_KHR) { return LDG_ERR_GPU_SWAPCHAIN_SUBOPTIMAL; }

    return LDG_ERR_AOK;
}

LDG_EXPORT uint32_t ldg_gpu_swapchain_present(void *vk, uint32_t swapchain_id, uint32_t img_idx)
{
    ldg_gpu_ctx_t *ctx = (ldg_gpu_ctx_t *)vk;
    VkPresentInfoKHR present_info = { .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR };
    VkSwapchainKHR vk_sc = VK_NULL_HANDLE;
    VkSemaphore render_finished = VK_NULL_HANDLE;
    ldg_gpu_swapchain_entry_t *sc = 0x0;
    uint32_t fidx = UINT32_MAX;
    uint32_t ret = 0;
    VkResult res = VK_SUCCESS;

    if (LDG_UNLIKELY(!ctx)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(ctx->is_init != LDG_TRUTH_TRUE)) { return LDG_ERR_GPU_NOT_INIT; }

    if (LDG_UNLIKELY(swapchain_id >= LDG_GPU_SWAPCHAIN_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    ret = ldg_mut_lock(&ctx->mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    sc = &ctx->swapchains[swapchain_id];
    if (LDG_UNLIKELY(!sc->in_use))
    {
        LDG_GPU_UNLOCK_OR_WARN(ctx);
        return LDG_ERR_GPU_SWAPCHAIN_NOT_FOUND;
    }

    fidx = sc->curr_frame_idx;
    vk_sc = (VkSwapchainKHR)sc->vk_swapchain;
    render_finished = (VkSemaphore)sc->frame_sync[fidx].render_finished_sem;
    present_info.waitSemaphoreCount = 1;
    present_info.pWaitSemaphores = &render_finished;
    present_info.swapchainCount = 1;
    present_info.pSwapchains = &vk_sc;
    present_info.pImageIndices = &img_idx;

    res = vkQueuePresentKHR((VkQueue)ctx->queue, &present_info);

    sc->curr_frame_idx = (fidx + 1) % LDG_GPU_FRAME_IN_FLIGHT;

    LDG_GPU_UNLOCK_OR_WARN(ctx);

    if (res == VK_ERROR_OUT_OF_DATE_KHR) { return LDG_ERR_GPU_SWAPCHAIN_OUT_OF_DATE; }

    if (res == VK_SUBOPTIMAL_KHR) { return LDG_ERR_GPU_SWAPCHAIN_SUBOPTIMAL; }

    if (LDG_UNLIKELY(res != VK_SUCCESS)) { return LDG_ERR_GPU_FRAME_PRESENT; }

    return LDG_ERR_AOK;
}

#endif
