/* Minimal Vulkan depth/geometry bring-up. No GL emulation or commercial assets. */
#include "gpu.h"
#include "scene_shaders.h"
#include <vulkan/vulkan.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __PS4__
void scene_ps4_image_ready(unsigned index);
#endif
#define W 1280
#define H 720
#define VK(call) do {VkResult vk_status_=(call);if(vk_status_!=VK_SUCCESS){fprintf(stderr,"%s: %d\n",#call,vk_status_);exit(1);}}while(0)
struct SceneGpu {
    VkInstance instance;VkPhysicalDevice physical;VkDevice device;VkQueue queue;
    VkSwapchainKHR swap;VkImage images[8],depth;VkImageView views[8],depth_view;
    VkFramebuffer targets[8];uint32_t count;VkDeviceMemory color_memory,depth_memory;
    VkRenderPass pass;VkPipelineLayout layout;VkPipeline pipeline;
    VkBuffer buffer;VkDeviceMemory memory;void *mapped;size_t capacity;
    VkCommandPool pool;VkCommandBuffer command;VkFence fence;
    VkBuffer readback;VkDeviceMemory readback_memory;
};
static uint32_t memory_type(SceneGpu *g,uint32_t mask,VkMemoryPropertyFlags wanted) {
    VkPhysicalDeviceMemoryProperties p;vkGetPhysicalDeviceMemoryProperties(g->physical,&p);
    for(uint32_t i=0;i<p.memoryTypeCount;++i)if((mask&(1u<<i)) && (p.memoryTypes[i].propertyFlags&wanted)==wanted)return i;
    fprintf(stderr,"No compatible Vulkan memory type\n");exit(1);
}
static VkDeviceMemory allocate(SceneGpu *g,VkMemoryRequirements r,VkMemoryPropertyFlags flags) {
    VkMemoryAllocateInfo a={.sType=VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,.allocationSize=r.size,.memoryTypeIndex=memory_type(g,r.memoryTypeBits,flags)};
    VkDeviceMemory m;VK(vkAllocateMemory(g->device,&a,NULL,&m));return m;
}
static VkImage image(SceneGpu *g,VkFormat format,VkImageUsageFlags usage,VkImageTiling tiling,VkMemoryPropertyFlags flags,VkDeviceMemory *memory) {
    VkImageCreateInfo i={.sType=VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,.imageType=VK_IMAGE_TYPE_2D,.format=format,.extent={W,H,1},.mipLevels=1,.arrayLayers=1,.samples=VK_SAMPLE_COUNT_1_BIT,.tiling=tiling,.usage=usage};
    VkImage im;VK(vkCreateImage(g->device,&i,NULL,&im));VkMemoryRequirements r;vkGetImageMemoryRequirements(g->device,im,&r);
    *memory=allocate(g,r,flags);VK(vkBindImageMemory(g->device,im,*memory,0));return im;
}
static VkImageView view(SceneGpu *g,VkImage image,VkFormat format,VkImageAspectFlags aspect) {
    VkImageViewCreateInfo v={.sType=VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,.image=image,.viewType=VK_IMAGE_VIEW_TYPE_2D,.format=format,.subresourceRange={aspect,0,1,0,1}};
    VkImageView result;VK(vkCreateImageView(g->device,&v,NULL,&result));return result;
}
SceneGpu *scene_gpu_create(size_t vertices) {
    if(!vertices || vertices>10000000)return NULL;
    SceneGpu *g=calloc(1,sizeof *g);if(!g)return NULL;g->capacity=vertices;
    VkInstanceCreateInfo ci={.sType=VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};VK(vkCreateInstance(&ci,NULL,&g->instance));
    uint32_t n=1;VK(vkEnumeratePhysicalDevices(g->instance,&n,&g->physical));if(!n)exit(1);
    uint32_t queues=0;vkGetPhysicalDeviceQueueFamilyProperties(g->physical,&queues,NULL);
    VkQueueFamilyProperties *qp=calloc(queues,sizeof *qp);if(!qp)exit(1);vkGetPhysicalDeviceQueueFamilyProperties(g->physical,&queues,qp);
    uint32_t family=0;while(family<queues && !(qp[family].queueFlags&VK_QUEUE_GRAPHICS_BIT))++family;free(qp);if(family==queues)exit(1);
    float priority=1;VkDeviceQueueCreateInfo q={.sType=VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,.queueFamilyIndex=family,.queueCount=1,.pQueuePriorities=&priority};
    VkDeviceCreateInfo d={.sType=VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,.queueCreateInfoCount=1,.pQueueCreateInfos=&q};
#ifdef __PS4__
    const char *ext=VK_KHR_SWAPCHAIN_EXTENSION_NAME;d.enabledExtensionCount=1;d.ppEnabledExtensionNames=&ext;
#endif
    VK(vkCreateDevice(g->physical,&d,NULL,&g->device));vkGetDeviceQueue(g->device,family,0,&g->queue);
    VkFormat color=VK_FORMAT_R8G8B8A8_UNORM;
#ifdef __PS4__
    color=VK_FORMAT_R8G8B8A8_SRGB;
    VkSwapchainCreateInfoKHR s={.sType=VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,.minImageCount=4,.imageFormat=color,.imageColorSpace=VK_COLOR_SPACE_SRGB_NONLINEAR_KHR,.imageExtent={W,H},.imageArrayLayers=1,.imageUsage=VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,.preTransform=VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR,.compositeAlpha=VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,.presentMode=VK_PRESENT_MODE_FIFO_KHR};
    VK(vkCreateSwapchainKHR(g->device,&s,NULL,&g->swap));VK(vkGetSwapchainImagesKHR(g->device,g->swap,&g->count,NULL));if(g->count>8)exit(1);
    VK(vkGetSwapchainImagesKHR(g->device,g->swap,&g->count,g->images));
    VkImageLayout final=VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
#else
    g->count=1;g->images[0]=image(g,color,VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT|VK_IMAGE_USAGE_TRANSFER_SRC_BIT,VK_IMAGE_TILING_OPTIMAL,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,&g->color_memory);
    VkBufferCreateInfo rb={.sType=VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,.size=W*H*4,.usage=VK_BUFFER_USAGE_TRANSFER_DST_BIT};
    VK(vkCreateBuffer(g->device,&rb,NULL,&g->readback));VkMemoryRequirements rr;vkGetBufferMemoryRequirements(g->device,g->readback,&rr);
    g->readback_memory=allocate(g,rr,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);VK(vkBindBufferMemory(g->device,g->readback,g->readback_memory,0));
    VkImageLayout final=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
#endif
    g->depth=image(g,VK_FORMAT_D32_SFLOAT,VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,VK_IMAGE_TILING_OPTIMAL,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,&g->depth_memory);
    g->depth_view=view(g,g->depth,VK_FORMAT_D32_SFLOAT,VK_IMAGE_ASPECT_DEPTH_BIT);
    VkAttachmentDescription a[2]={
      {.format=color,.samples=VK_SAMPLE_COUNT_1_BIT,.loadOp=VK_ATTACHMENT_LOAD_OP_CLEAR,.storeOp=VK_ATTACHMENT_STORE_OP_STORE,.stencilLoadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE,.stencilStoreOp=VK_ATTACHMENT_STORE_OP_DONT_CARE,.initialLayout=VK_IMAGE_LAYOUT_UNDEFINED,.finalLayout=final},
      {.format=VK_FORMAT_D32_SFLOAT,.samples=VK_SAMPLE_COUNT_1_BIT,.loadOp=VK_ATTACHMENT_LOAD_OP_CLEAR,.storeOp=VK_ATTACHMENT_STORE_OP_DONT_CARE,.stencilLoadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE,.stencilStoreOp=VK_ATTACHMENT_STORE_OP_DONT_CARE,.initialLayout=VK_IMAGE_LAYOUT_UNDEFINED,.finalLayout=VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL}};
    VkAttachmentReference cr={0,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL},dr={1,VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
    VkSubpassDescription sub={.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS,.colorAttachmentCount=1,.pColorAttachments=&cr,.pDepthStencilAttachment=&dr};
    VkSubpassDependency dep={.srcSubpass=VK_SUBPASS_EXTERNAL,.dstSubpass=0,.srcStageMask=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT|VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT,.dstStageMask=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT|VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT,.dstAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT|VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT};
    VkRenderPassCreateInfo rp={.sType=VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,.attachmentCount=2,.pAttachments=a,.subpassCount=1,.pSubpasses=&sub,.dependencyCount=1,.pDependencies=&dep};VK(vkCreateRenderPass(g->device,&rp,NULL,&g->pass));
    for(uint32_t i=0;i<g->count;++i){g->views[i]=view(g,g->images[i],color,VK_IMAGE_ASPECT_COLOR_BIT);VkImageView attachments[]={g->views[i],g->depth_view};
        VkFramebufferCreateInfo fb={.sType=VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,.renderPass=g->pass,.attachmentCount=2,.pAttachments=attachments,.width=W,.height=H,.layers=1};VK(vkCreateFramebuffer(g->device,&fb,NULL,&g->targets[i]));}
    VkBufferCreateInfo b={.sType=VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,.size=vertices*sizeof(SceneVertex),.usage=VK_BUFFER_USAGE_VERTEX_BUFFER_BIT};VK(vkCreateBuffer(g->device,&b,NULL,&g->buffer));
    VkMemoryRequirements req;vkGetBufferMemoryRequirements(g->device,g->buffer,&req);g->memory=allocate(g,req,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);VK(vkBindBufferMemory(g->device,g->buffer,g->memory,0));VK(vkMapMemory(g->device,g->memory,0,VK_WHOLE_SIZE,0,&g->mapped));
    VkPipelineLayoutCreateInfo pl={.sType=VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};VK(vkCreatePipelineLayout(g->device,&pl,NULL,&g->layout));
    VkShaderModule modules[2];VkShaderModuleCreateInfo sm={.sType=VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,.codeSize=sizeof scene_vert,.pCode=scene_vert};VK(vkCreateShaderModule(g->device,&sm,NULL,&modules[0]));sm.codeSize=sizeof scene_frag;sm.pCode=scene_frag;VK(vkCreateShaderModule(g->device,&sm,NULL,&modules[1]));
    VkPipelineShaderStageCreateInfo stages[2]={{.sType=VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,.stage=VK_SHADER_STAGE_VERTEX_BIT,.module=modules[0],.pName="main"},{.sType=VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,.stage=VK_SHADER_STAGE_FRAGMENT_BIT,.module=modules[1],.pName="main"}};
    VkVertexInputBindingDescription vb={0,sizeof(SceneVertex),VK_VERTEX_INPUT_RATE_VERTEX};VkVertexInputAttributeDescription at[2]={{0,0,VK_FORMAT_R32G32B32A32_SFLOAT,0},{1,0,VK_FORMAT_R32G32B32A32_SFLOAT,16}};
    VkPipelineVertexInputStateCreateInfo vi={.sType=VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,.vertexBindingDescriptionCount=1,.pVertexBindingDescriptions=&vb,.vertexAttributeDescriptionCount=2,.pVertexAttributeDescriptions=at};
    VkPipelineInputAssemblyStateCreateInfo ia={.sType=VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,.topology=VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
    VkViewport vp={0,0,W,H,0,1};VkRect2D sc={{0,0},{W,H}};VkPipelineViewportStateCreateInfo vs={.sType=VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,.viewportCount=1,.pViewports=&vp,.scissorCount=1,.pScissors=&sc};
    VkPipelineRasterizationStateCreateInfo rs={.sType=VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,.polygonMode=VK_POLYGON_MODE_FILL,.cullMode=VK_CULL_MODE_NONE,.lineWidth=1};
    VkPipelineMultisampleStateCreateInfo ms={.sType=VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,.rasterizationSamples=VK_SAMPLE_COUNT_1_BIT};
    VkPipelineDepthStencilStateCreateInfo ds={.sType=VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,.depthTestEnable=VK_TRUE,.depthWriteEnable=VK_TRUE,.depthCompareOp=VK_COMPARE_OP_LESS};
    VkPipelineColorBlendAttachmentState ba={.colorWriteMask=15};VkPipelineColorBlendStateCreateInfo cb={.sType=VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,.attachmentCount=1,.pAttachments=&ba};
    VkGraphicsPipelineCreateInfo pi={.sType=VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,.stageCount=2,.pStages=stages,.pVertexInputState=&vi,.pInputAssemblyState=&ia,.pViewportState=&vs,.pRasterizationState=&rs,.pMultisampleState=&ms,.pDepthStencilState=&ds,.pColorBlendState=&cb,.layout=g->layout,.renderPass=g->pass};VK(vkCreateGraphicsPipelines(g->device,VK_NULL_HANDLE,1,&pi,NULL,&g->pipeline));
    for(unsigned i=0;i<2;++i)vkDestroyShaderModule(g->device,modules[i],NULL);
    VkCommandPoolCreateInfo cp={.sType=VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,.flags=VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,.queueFamilyIndex=family};VK(vkCreateCommandPool(g->device,&cp,NULL,&g->pool));
    VkCommandBufferAllocateInfo ca={.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,.commandPool=g->pool,.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY,.commandBufferCount=1};VK(vkAllocateCommandBuffers(g->device,&ca,&g->command));
    VkFenceCreateInfo f={.sType=VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};VK(vkCreateFence(g->device,&f,NULL,&g->fence));return g;
}
void scene_gpu_draw(SceneGpu *g,const SceneVertex *vertices,size_t count) {
    if(count>g->capacity)exit(1);uint32_t index=0;
#ifdef __PS4__
    VK(vkResetFences(g->device,1,&g->fence));VK(vkAcquireNextImageKHR(g->device,g->swap,2000000000ull,VK_NULL_HANDLE,g->fence,&index));VK(vkWaitForFences(g->device,1,&g->fence,VK_TRUE,2000000000ull));
    if(index>=g->count)exit(1);
    scene_ps4_image_ready(index);
#endif
    memcpy(g->mapped,vertices,count*sizeof *vertices);VkMappedMemoryRange range={.sType=VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,.memory=g->memory,.size=VK_WHOLE_SIZE};VK(vkFlushMappedMemoryRanges(g->device,1,&range));
    VK(vkResetCommandBuffer(g->command,0));VkCommandBufferBeginInfo begin={.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};VK(vkBeginCommandBuffer(g->command,&begin));
    VkMemoryBarrier mb={.sType=VK_STRUCTURE_TYPE_MEMORY_BARRIER,.srcAccessMask=VK_ACCESS_HOST_WRITE_BIT,.dstAccessMask=VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT};vkCmdPipelineBarrier(g->command,VK_PIPELINE_STAGE_HOST_BIT,VK_PIPELINE_STAGE_VERTEX_INPUT_BIT,0,1,&mb,0,NULL,0,NULL);
    VkClearValue clear[2]={{{.05f,.07f,.1f,1}},{.depthStencil={1,0}}};
    VkRenderPassBeginInfo rp={.sType=VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,.renderPass=g->pass,.framebuffer=g->targets[index],.renderArea={{0,0},{W,H}},.clearValueCount=2,.pClearValues=clear};vkCmdBeginRenderPass(g->command,&rp,VK_SUBPASS_CONTENTS_INLINE);
    VkDeviceSize offset=0;vkCmdBindPipeline(g->command,VK_PIPELINE_BIND_POINT_GRAPHICS,g->pipeline);vkCmdBindVertexBuffers(g->command,0,1,&g->buffer,&offset);vkCmdDraw(g->command,(uint32_t)count,1,0,0);vkCmdEndRenderPass(g->command);
#ifndef __PS4__
    VkMemoryBarrier ready={.sType=VK_STRUCTURE_TYPE_MEMORY_BARRIER,.srcAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,.dstAccessMask=VK_ACCESS_TRANSFER_READ_BIT};
    vkCmdPipelineBarrier(g->command,VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,1,&ready,0,NULL,0,NULL);
    VkBufferImageCopy copy={.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},.imageExtent={W,H,1}};
    vkCmdCopyImageToBuffer(g->command,g->images[0],VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,g->readback,1,&copy);
    VkMemoryBarrier host={.sType=VK_STRUCTURE_TYPE_MEMORY_BARRIER,.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT,.dstAccessMask=VK_ACCESS_HOST_READ_BIT};vkCmdPipelineBarrier(g->command,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&host,0,NULL,0,NULL);
#endif
    VK(vkEndCommandBuffer(g->command));VkSubmitInfo submit={.sType=VK_STRUCTURE_TYPE_SUBMIT_INFO,.commandBufferCount=1,.pCommandBuffers=&g->command};VK(vkResetFences(g->device,1,&g->fence));VK(vkQueueSubmit(g->queue,1,&submit,g->fence));VK(vkWaitForFences(g->device,1,&g->fence,VK_TRUE,2000000000ull));
#ifdef __PS4__
    VkPresentInfoKHR present={.sType=VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,.swapchainCount=1,.pSwapchains=&g->swap,.pImageIndices=&index};VK(vkQueuePresentKHR(g->queue,&present));
#endif
}
void scene_gpu_capture(SceneGpu *g,const char *path) {
#ifndef __PS4__
    void *p;VK(vkMapMemory(g->device,g->readback_memory,0,VK_WHOLE_SIZE,0,&p));
    VkMappedMemoryRange range={.sType=VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,.memory=g->readback_memory,.size=VK_WHOLE_SIZE};VK(vkInvalidateMappedMemoryRanges(g->device,1,&range));
    FILE *f=fopen(path,"wbx");if(!f)exit(1);fprintf(f,"P6\n%d %d\n255\n",W,H);
    for(unsigned y=0;y<H;++y)for(unsigned x=0;x<W;++x)if(fwrite((char *)p+(y*W+x)*4,1,3,f)!=3)exit(1);
    if(fclose(f))exit(1);vkUnmapMemory(g->device,g->readback_memory);
#else
    (void)g;(void)path;
#endif
}
void scene_gpu_destroy(SceneGpu *g) {
    if(!g)return;VK(vkDeviceWaitIdle(g->device));vkDestroyFence(g->device,g->fence,NULL);vkDestroyCommandPool(g->device,g->pool,NULL);
    vkDestroyPipeline(g->device,g->pipeline,NULL);vkDestroyPipelineLayout(g->device,g->layout,NULL);
    vkUnmapMemory(g->device,g->memory);vkDestroyBuffer(g->device,g->buffer,NULL);vkFreeMemory(g->device,g->memory,NULL);
    for(uint32_t i=0;i<g->count;++i){vkDestroyFramebuffer(g->device,g->targets[i],NULL);vkDestroyImageView(g->device,g->views[i],NULL);}
    vkDestroyRenderPass(g->device,g->pass,NULL);vkDestroyImageView(g->device,g->depth_view,NULL);vkDestroyImage(g->device,g->depth,NULL);vkFreeMemory(g->device,g->depth_memory,NULL);
#ifdef __PS4__
    vkDestroySwapchainKHR(g->device,g->swap,NULL);
#else
    vkDestroyBuffer(g->device,g->readback,NULL);vkFreeMemory(g->device,g->readback_memory,NULL);
    vkDestroyImage(g->device,g->images[0],NULL);vkFreeMemory(g->device,g->color_memory,NULL);
#endif
    vkDestroyDevice(g->device,NULL);vkDestroyInstance(g->instance,NULL);free(g);
}
