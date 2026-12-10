#include "cgltf.h"
#include "test_sdl3/Application.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <volk.h>

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_keycode.h>
#include <SDL3/SDL_video.h>
#include <SDL3/SDL_vulkan.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <vulkan/vulkan_core.h>

#define MAX_FRAMES_IN_FLIGHT 2

typedef struct Vertex
{
    float pos[2];
    float color[3];
} Vertex;

static uint32_t find_memory_type(
    uint32_t type_filter,
    VkMemoryPropertyFlags properties,
    VkPhysicalDeviceMemoryProperties *mem_properties
)
{
    for (uint32_t i = 0; i < mem_properties->memoryTypeCount; ++i)
    {
        const VkMemoryPropertyFlags property_flags =
            mem_properties->memoryTypes[i].propertyFlags;

        if (
            (type_filter & (1 << i)) &&
            ((property_flags & properties) == properties)
        )
        {
            return i;
        }
    }

    exit(EXIT_FAILURE);
}

static void transition_image_layout(
    VkCommandBuffer command_buffer,
    VkImage *images,
    uint32_t image_index,
    VkImageLayout old_layout,
    VkImageLayout new_layout,
    VkAccessFlags2 src_access_mask,
    VkAccessFlags2 dst_access_mask,
    VkPipelineStageFlags2 src_stage_mask,
    VkPipelineStageFlags2 dst_stage_mask
)
{
    VkImageMemoryBarrier2 barrier = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
        .pNext = NULL,
        .srcStageMask = src_stage_mask,
        .srcAccessMask = src_access_mask,
        .dstStageMask = dst_stage_mask,
        .dstAccessMask = dst_access_mask,
        .oldLayout = old_layout,
        .newLayout = new_layout,
        .srcQueueFamilyIndex = 0,
        .dstQueueFamilyIndex = 0,
        .image = images[image_index],
        .subresourceRange = (VkImageSubresourceRange){
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .baseMipLevel = 0,
            .levelCount = 1,
            .baseArrayLayer = 0,
            .layerCount = 1
        }
    };
    VkDependencyInfo dependency_info = {
        .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
        .pNext = NULL,
        .dependencyFlags = 0,
        .imageMemoryBarrierCount = 1,
        .pImageMemoryBarriers = &barrier
    };
    vkCmdPipelineBarrier2(command_buffer, &dependency_info);
}

static void record_command_buffer(
    VkCommandBuffer command_buffer,
    VkImage *images,
    VkImageView *views,
    uint32_t image_index,
    VkExtent2D extent,
    VkPipeline pipeline,
    VkViewport *viewport,
    VkRect2D *scissor,
    VkBuffer *buffers
)
{
    VkCommandBufferBeginInfo begin_info = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .pNext = NULL,
        .flags = 0,
        .pInheritanceInfo = NULL
    };
    vkBeginCommandBuffer(command_buffer, &begin_info);
    transition_image_layout(
        command_buffer, images, image_index,
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        0,
        VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT
    );
    VkClearValue clear_color = {.color = {.float32 = {
        0.0f, 0.0f, 0.0f, 1.0f
    }}};
    VkRenderingAttachmentInfo attachment_info = {
        .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
        .pNext = NULL,
        .imageView = views[image_index],
        .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        .resolveMode = 0,
        .resolveImageView = 0,
        .resolveImageLayout = 0,
        .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
        .clearValue = clear_color
    };
    VkRenderingInfo rendering_info = {
        .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
        .pNext = NULL,
        .flags = 0,
        .renderArea = {
            .offset = {0, 0},
            .extent = extent
        },
        .layerCount = 1,
        .viewMask = 0,
        .colorAttachmentCount = 1,
        .pColorAttachments = &attachment_info,
        .pDepthAttachment = NULL,
        .pStencilAttachment = NULL
    };
    vkCmdBeginRendering(command_buffer, &rendering_info);
    vkCmdBindPipeline(command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
    VkDeviceSize offset = 0;
    vkCmdBindVertexBuffers(command_buffer, 0, 1, buffers, &offset);
    vkCmdSetViewport(command_buffer, 0, 1, viewport);
    vkCmdSetScissor(command_buffer, 0, 1, scissor);
    vkCmdDraw(command_buffer, 3, 1, 0, 0);
    vkCmdEndRendering(command_buffer);
    transition_image_layout(
        command_buffer, images, image_index,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
        VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
        0,
        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
        VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT
    );
    vkEndCommandBuffer(command_buffer);
}

static VKAPI_ATTR VkBool32 VKAPI_CALL debug_callback(
    VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
    VkDebugUtilsMessageTypeFlagsEXT messageTypes,
    const VkDebugUtilsMessengerCallbackDataEXT *pCallbackData,
    void *pUserData
)
{
    (void)messageTypes;
    (void)pUserData;

    if (messageSeverity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT)
        printf("V ");
    if (messageSeverity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT)
        printf("I ");
    if (messageSeverity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT)
        printf("W ");
    if (messageSeverity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)
        printf("E ");
    printf("%s\n", pCallbackData->pMessage);
    return VK_FALSE;
}

int main(void)
{
    int result = EXIT_FAILURE;

    Application application = {0};
    application_init(&application);

    cgltf_options gltf_options = {0};
    cgltf_data *gltf_data = NULL;
    cgltf_result gltf_result = cgltf_parse_file(&gltf_options, "./models/VL60k-1737.gltf", &gltf_data);
    if (gltf_result != cgltf_result_success)
    {
        return EXIT_FAILURE;
    }

    cgltf_free(gltf_data);

    uint32_t ext_count = 3;
    // const char *const *extensions = SDL_Vulkan_GetInstanceExtensions(&ext_count);
    const char *const extensions[] = {VK_KHR_SURFACE_EXTENSION_NAME, "VK_KHR_wayland_surface", VK_EXT_DEBUG_UTILS_EXTENSION_NAME};
    const char *const layers[] = {"VK_LAYER_KHRONOS_validation"};
    for (uint32_t i = 0; i < ext_count; ++i)
    {
        printf("%s\n", extensions[i]);
    }
    uint32_t api_version;
    vkEnumerateInstanceVersion(&api_version);

    VkApplicationInfo app_info = {
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pNext = NULL,
        .pApplicationName = "Learn Vulkan",
        .applicationVersion = 1,
        .pEngineName = NULL,
        .engineVersion = 1,
        .apiVersion = api_version
    };

    VkDebugUtilsMessengerCreateInfoEXT debug_ci = {
        .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
        .pNext = NULL,
        .flags = 0,
        .messageSeverity =
            VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
            VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT |
            VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
            VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
        .messageType =
            VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
            VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
            VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
            // VK_DEBUG_UTILS_MESSAGE_TYPE_DEVICE_ADDRESS_BINDING_BIT_EXT,
        .pfnUserCallback = debug_callback,
        .pUserData = NULL
    };

    VkInstanceCreateInfo ci1 = {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pNext = &debug_ci,
        .flags = 0,
        .pApplicationInfo = &app_info,
        .enabledLayerCount = 1,
        .ppEnabledLayerNames = layers,
        .enabledExtensionCount = ext_count,
        .ppEnabledExtensionNames = extensions
    };

    VkInstance instance;
    if (vkCreateInstance(&ci1, NULL, &instance) != VK_SUCCESS)
    {
        return EXIT_FAILURE;
    }

    volkLoadInstance(instance);

    VkDebugUtilsMessengerEXT messenger;
    if (vkCreateDebugUtilsMessengerEXT(instance, &debug_ci, NULL, &messenger) != VK_SUCCESS)
    {
        return EXIT_FAILURE;
    }

    uint32_t phys_count;
    vkEnumeratePhysicalDevices(instance, &phys_count, NULL);

    VkPhysicalDevice *phys_devices = malloc(sizeof(VkPhysicalDevice) * phys_count);
    vkEnumeratePhysicalDevices(instance, &phys_count, phys_devices);

    for (uint32_t i = 0; i < phys_count; ++i)
    {
        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(phys_devices[i], &props);
        printf("%d: %s\n", i, props.deviceName);
    }
    VkPhysicalDevice phys_device = phys_devices[0];

    uint32_t fam_prop_count;
    vkGetPhysicalDeviceQueueFamilyProperties(phys_device, &fam_prop_count, NULL);

    VkQueueFamilyProperties* queue_props = malloc(sizeof(VkQueueFamilyProperties) * fam_prop_count);
    vkGetPhysicalDeviceQueueFamilyProperties(phys_device, &fam_prop_count, queue_props);

    for (uint32_t i = 0; i < fam_prop_count; ++i)
    {
        printf("%2d: %3d    ", i, queue_props[i].queueCount);
        VkQueueFlags flags = queue_props[i].queueFlags;
        if (flags & VK_QUEUE_GRAPHICS_BIT)
            printf(" G");
        if (flags & VK_QUEUE_COMPUTE_BIT)
            printf(" C");
        if (flags & VK_QUEUE_TRANSFER_BIT)
            printf(" T");
        if (flags & VK_QUEUE_SPARSE_BINDING_BIT)
            printf(" SB");
        if (flags & VK_QUEUE_PROTECTED_BIT)
            printf(" P");
        if (flags & VK_QUEUE_VIDEO_DECODE_BIT_KHR)
            printf(" VD");
        if (flags & VK_QUEUE_VIDEO_ENCODE_BIT_KHR)
            printf(" VE");
        if (flags & VK_QUEUE_OPTICAL_FLOW_BIT_NV)
            printf(" OF");
        if (flags & VK_QUEUE_DATA_GRAPH_BIT_ARM)
            printf(" DG");
        printf("\n");
    }

    float quueue_priority = 0.5f;
    VkDeviceQueueCreateInfo dev_queue_ci = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .pNext = NULL,
        .flags = 0,
        .queueFamilyIndex = 0,
        .queueCount = 1,
        .pQueuePriorities = &quueue_priority
    };

    const char* ext_name = VK_KHR_SWAPCHAIN_EXTENSION_NAME;

    VkPhysicalDeviceFeatures features;
    vkGetPhysicalDeviceFeatures(phys_device, &features);

    VkPhysicalDeviceVulkan13Features f13 = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
        .pNext = NULL
    };

    VkPhysicalDeviceVulkan11Features f11 = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES,
        .pNext = &f13
    };

    VkPhysicalDeviceFeatures2 features2 = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
        .pNext = &f11
    };
    vkGetPhysicalDeviceFeatures2(phys_device, &features2);

    VkDeviceCreateInfo dev_ci = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .pNext = &features2,
        .flags = 0,
        .queueCreateInfoCount = 1,
        .pQueueCreateInfos = &dev_queue_ci,
        .enabledLayerCount = 0,
        .ppEnabledLayerNames = NULL,
        .enabledExtensionCount = 1,
        .ppEnabledExtensionNames = &ext_name,
        .pEnabledFeatures = NULL
    };

    VkDevice device;
    if (vkCreateDevice(phys_device, &dev_ci, NULL, &device) != VK_SUCCESS)
    {
        return EXIT_FAILURE;
    }

    volkLoadDevice(device);

    VkQueue queue;
    vkGetDeviceQueue(device, 0, 0, &queue);

    VkSurfaceKHR surface;
    if (!SDL_Vulkan_CreateSurface(application.window, instance, NULL, &surface))
    {
        return EXIT_FAILURE;
    }
    printf("Surface norm\n");

    VkSurfaceCapabilitiesKHR capab;
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(phys_device, surface, &capab);

    uint32_t formats_num;
    vkGetPhysicalDeviceSurfaceFormatsKHR(phys_device, surface, &formats_num, NULL);

    VkSurfaceFormatKHR *formats = malloc(sizeof(VkSurfaceFormatKHR) * formats_num);
    vkGetPhysicalDeviceSurfaceFormatsKHR(phys_device, surface, &formats_num, formats);

    VkExtent2D extent = capab.currentExtent;
    if (extent.width == UINT32_MAX)
    {

    }
    int width, height;
    SDL_GetWindowSize(application.window, &width, &height);

    if ((uint32_t)width < capab.minImageExtent.width)
        width = capab.minImageExtent.width;
    if ((uint32_t)width > capab.maxImageExtent.width)
        width = capab.maxImageExtent.width;
    if ((uint32_t)height < capab.minImageExtent.height)
        height = capab.minImageExtent.height;
    if ((uint32_t)height > capab.maxImageExtent.height)
        height = capab.maxImageExtent.height;
    extent.width = width;
    extent.height = height;

    VkFormat format = VK_FORMAT_B8G8R8A8_SRGB;

    VkSwapchainCreateInfoKHR swapchan_ci = {
        .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
        .pNext = NULL,
        .flags = 0,
        .surface = surface,
        .minImageCount = 3,
        .imageFormat = format,
        .imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR,
        .imageExtent = extent,
        .imageArrayLayers = 1,
        .imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
        .imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .queueFamilyIndexCount = 0,
        .pQueueFamilyIndices = NULL,
        .preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR,
        .compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
        .presentMode = VK_PRESENT_MODE_MAILBOX_KHR,
        .clipped = true,
        .oldSwapchain = NULL
    };

    VkSwapchainKHR swapchain;
    if (vkCreateSwapchainKHR(device, &swapchan_ci, NULL, &swapchain) != VK_SUCCESS)
    {
        return EXIT_FAILURE;
    }

    uint32_t img_count;
    vkGetSwapchainImagesKHR(device, swapchain, &img_count, NULL);

    VkImage *images = malloc(sizeof(VkImage) * img_count);
    vkGetSwapchainImagesKHR(device, swapchain, &img_count, images);

    VkImageView *views = malloc(sizeof(VkImageView) * img_count);

    for (uint32_t i = 0; i < img_count; ++i)
    {
        VkImageViewCreateInfo iv_ci = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .pNext = NULL,
            .flags = 0,
            .image = images[i],
            .viewType = VK_IMAGE_VIEW_TYPE_2D,
            .format = format,
            .components = (VkComponentMapping){
                .r = VK_COMPONENT_SWIZZLE_IDENTITY,
                .g = VK_COMPONENT_SWIZZLE_IDENTITY,
                .b = VK_COMPONENT_SWIZZLE_IDENTITY,
                .a = VK_COMPONENT_SWIZZLE_IDENTITY
            },
            .subresourceRange = (VkImageSubresourceRange){
                .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .baseMipLevel = 0,
                .levelCount = 1,
                .baseArrayLayer = 0,
                .layerCount = 1
            }
        };

        if (vkCreateImageView(device, &iv_ci, NULL, &views[i]) != VK_SUCCESS)
        {
            return EXIT_FAILURE;
        }
    }

    FILE* file = fopen("./shaders/slang.spv", "rb");
    fseek(file, 0, SEEK_END);
    long fsize = ftell(file);
    rewind(file);
    char *shader_buf = malloc(fsize + 1);
    fread(shader_buf, fsize, 1, file);
    shader_buf[fsize] = '\0';
    fclose(file);

    VkShaderModuleCreateInfo sh_mod_ci = {
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .pNext = NULL,
        .flags = 0,
        .codeSize = fsize,
        .pCode = (const uint32_t*)shader_buf
    };

    VkShaderModule shader_module;
    if (vkCreateShaderModule(device, &sh_mod_ci, NULL, &shader_module) != VK_SUCCESS)
    {
        return EXIT_FAILURE;
    }

    VkPipelineShaderStageCreateInfo vert_shader_stage_info = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        .pNext = NULL,
        .flags = 0,
        .stage = VK_SHADER_STAGE_VERTEX_BIT,
        .module = shader_module,
        .pName = "vertMain",
        .pSpecializationInfo = NULL
    };

    VkPipelineShaderStageCreateInfo frag_shader_stage_info = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        .pNext = NULL,
        .flags = 0,
        .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
        .module = shader_module,
        .pName = "fragMain",
        .pSpecializationInfo = NULL
    };

    VkPipelineShaderStageCreateInfo shader_stages[] = {vert_shader_stage_info, frag_shader_stage_info};
    VkDynamicState dynamic_states[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dyn_state_ci = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
        .pNext = NULL,
        .flags = 0,
        .dynamicStateCount = 2,
        .pDynamicStates = dynamic_states
    };
    VkVertexInputBindingDescription vi_bind_desc = {
        .binding = 0,
        .stride = sizeof(Vertex),
        .inputRate = VK_VERTEX_INPUT_RATE_VERTEX
    };
    VkVertexInputAttributeDescription vi_attr_desc[2] = {
        (VkVertexInputAttributeDescription){
            .location = 0,
            .binding = 0,
            .format = VK_FORMAT_R32G32_SFLOAT,
            .offset = offsetof(Vertex, pos)
        },
        (VkVertexInputAttributeDescription){
            .location = 1,
            .binding = 0,
            .format = VK_FORMAT_R32G32B32_SFLOAT,
            .offset = offsetof(Vertex, color)
        }
    };
    VkPipelineVertexInputStateCreateInfo vertex_input_info = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
        .pNext = NULL,
        .flags = 0,
        .vertexBindingDescriptionCount = 1,
        .pVertexBindingDescriptions = &vi_bind_desc,
        .vertexAttributeDescriptionCount = 2,
        .pVertexAttributeDescriptions = vi_attr_desc
    };
    Vertex vertices[] = {
        (Vertex){
            .pos = {0.0f, -0.5f},
            .color = {1.0f, 1.0f, 0.0f}
        },
        (Vertex){
            .pos = {0.5f, 0.5f},
            .color = {0.0f, 1.0f, 0.0f}
        },
        (Vertex){
            .pos = {-0.5f, 0.5f},
            .color = {0.0f, 0.0f, 1.0f}
        }
    };
    VkBufferCreateInfo buffer_info = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .pNext = NULL,
        .flags = 0,
        .size = sizeof(Vertex) * 3,
        .usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .queueFamilyIndexCount = 0,
        .pQueueFamilyIndices = NULL
    };
    VkBuffer vertex_buffer;
    VkDeviceMemory vertex_memory;
    if (vkCreateBuffer(device, &buffer_info, NULL, &vertex_buffer) != VK_SUCCESS)
    {
        return EXIT_FAILURE;
    }

    VkMemoryRequirements mem_requirements;
    vkGetBufferMemoryRequirements(device, vertex_buffer, &mem_requirements);
    VkPhysicalDeviceMemoryProperties mem_properties;
    vkGetPhysicalDeviceMemoryProperties(phys_device, &mem_properties);
    VkMemoryAllocateInfo memory_allocate_info = {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .pNext = NULL,
        .allocationSize = mem_requirements.size,
        .memoryTypeIndex = find_memory_type(mem_requirements.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &mem_properties)
    };
    if (vkAllocateMemory(device, &memory_allocate_info, NULL, &vertex_memory) != VK_SUCCESS)
    {
        return EXIT_FAILURE;
    }

    vkBindBufferMemory(device, vertex_buffer, vertex_memory, 0);
    void* data;
    vkMapMemory(device, vertex_memory, 0, buffer_info.size, 0, &data);
    memcpy(data, vertices, buffer_info.size);
    vkUnmapMemory(device, vertex_memory);

    VkPipelineInputAssemblyStateCreateInfo input_assembly = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
        .pNext = NULL,
        .flags = 0,
        .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
        .primitiveRestartEnable = VK_FALSE
    };
    VkViewport viewport = {0.0f, 0.0f, width, height, 0.0f, 1.0f};
    VkRect2D scissor = {(VkOffset2D){0, 0}, extent};
    VkPipelineViewportStateCreateInfo viewport_state_ci = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
        .pNext = NULL,
        .flags = 0,
        .viewportCount = 1,
        .pViewports = &viewport,
        .scissorCount = 1,
        .pScissors = &scissor
    };
    VkPipelineRasterizationStateCreateInfo raster_ci = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        .pNext = NULL,
        .flags = 0,
        .depthClampEnable = VK_FALSE,
        .rasterizerDiscardEnable = VK_FALSE,
        .polygonMode = VK_POLYGON_MODE_FILL,
        .cullMode = VK_CULL_MODE_BACK_BIT,
        .frontFace = VK_FRONT_FACE_CLOCKWISE,
        .depthBiasEnable = VK_FALSE,
        .depthBiasConstantFactor = 0.0f,
        .depthBiasClamp = 0.0f,
        .depthBiasSlopeFactor = 0.0f,
        .lineWidth = 1.0f
    };
    VkPipelineMultisampleStateCreateInfo multisampling = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
        .pNext = NULL,
        .flags = 0,
        .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
        .sampleShadingEnable = VK_FALSE,
        .minSampleShading = 0.0f,
        .pSampleMask = NULL,
        .alphaToCoverageEnable = VK_FALSE,
        .alphaToOneEnable = VK_FALSE
    };
    VkPipelineColorBlendAttachmentState color_blend_attachment = {
        .blendEnable = VK_FALSE,
        .colorWriteMask =
            VK_COLOR_COMPONENT_R_BIT |
            VK_COLOR_COMPONENT_G_BIT |
            VK_COLOR_COMPONENT_B_BIT |
            VK_COLOR_COMPONENT_A_BIT
    };
    VkPipelineColorBlendStateCreateInfo color_blending = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        .pNext = NULL,
        .flags = 0,
        .logicOpEnable = VK_FALSE,
        .logicOp = VK_LOGIC_OP_COPY,
        .attachmentCount = 1,
        .pAttachments = &color_blend_attachment
    };
    VkPipelineLayout pipeline_layout;
    VkPipelineLayoutCreateInfo pipeline_layout_info = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .pNext = NULL,
        .flags = 0,
        .setLayoutCount = 0,
        .pSetLayouts = NULL,
        .pushConstantRangeCount = 0,
        .pPushConstantRanges = NULL
    };
    if (vkCreatePipelineLayout(device, &pipeline_layout_info, NULL, &pipeline_layout) != VK_SUCCESS)
    {
        return EXIT_FAILURE;
    }

    VkPipelineRenderingCreateInfo rendering_ci = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
        .pNext = NULL,
        .colorAttachmentCount = 1,
        .pColorAttachmentFormats = &format
    };

    VkGraphicsPipelineCreateInfo pipeline_ci = {
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .pNext = &rendering_ci,
        .flags = 0,
        .stageCount = 2,
        .pStages = shader_stages,
        .pVertexInputState = &vertex_input_info,
        .pInputAssemblyState = &input_assembly,
        .pTessellationState = NULL,
        .pViewportState = &viewport_state_ci,
        .pRasterizationState = &raster_ci,
        .pMultisampleState = &multisampling,
        .pDepthStencilState = NULL,
        .pColorBlendState = &color_blending,
        .pDynamicState = &dyn_state_ci,
        .layout = pipeline_layout,
        .renderPass = NULL
    };

    VkPipeline graphics_pipeline;
    if (vkCreateGraphicsPipelines(device, NULL, 1, &pipeline_ci, NULL, &graphics_pipeline) != VK_SUCCESS)
    {
        return EXIT_FAILURE;
    }


    VkCommandPool command_pool;
    VkCommandPoolCreateInfo command_pool_ci = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .pNext = NULL,
        .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
        .queueFamilyIndex = 0
    };
    if (vkCreateCommandPool(device, &command_pool_ci, NULL, &command_pool) != VK_SUCCESS)
    {
        return EXIT_FAILURE;
    }
    VkCommandBuffer command_buffers[MAX_FRAMES_IN_FLIGHT];
    VkCommandBufferAllocateInfo command_buffer_alloc_info = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .pNext = NULL,
        .commandPool = command_pool,
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = MAX_FRAMES_IN_FLIGHT
    };
    if (vkAllocateCommandBuffers(device, &command_buffer_alloc_info, command_buffers) != VK_SUCCESS)
    {
        return EXIT_FAILURE;
    }

    VkSemaphore present_complete_semaphores[MAX_FRAMES_IN_FLIGHT];
    VkSemaphore render_finished_semaphores[MAX_FRAMES_IN_FLIGHT];
    VkFence in_flight_fences[MAX_FRAMES_IN_FLIGHT];

    VkSemaphoreCreateInfo semaphore_create_info = {
        .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
        .pNext = NULL,
        .flags = 0
    };

    VkFenceCreateInfo fence_create_info = {
        .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
        .pNext = NULL,
        .flags = VK_FENCE_CREATE_SIGNALED_BIT
    };

    for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i)
    {
        if (vkCreateSemaphore(device, &semaphore_create_info, NULL, &present_complete_semaphores[i]) != VK_SUCCESS)
        {
            return EXIT_FAILURE;
        }

        if (vkCreateSemaphore(device, &semaphore_create_info, NULL, &render_finished_semaphores[i]) != VK_SUCCESS)
        {
            return EXIT_FAILURE;
        }

        if (vkCreateFence(device, &fence_create_info, NULL, &in_flight_fences[i]) != VK_SUCCESS)
        {
            return EXIT_FAILURE;
        }
    }

    bool quit = false;
    uint32_t frame_index = 0;
    while (!quit)
    {
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            if (
                (event.type == SDL_EVENT_QUIT) ||
                (event.type == SDL_EVENT_KEY_DOWN &&
                    event.key.key == SDLK_ESCAPE)
            )
            {
                quit = true;
            }
        }

        vkWaitForFences(device, 1, &in_flight_fences[frame_index], VK_TRUE, UINT64_MAX);
        vkResetFences(device, 1, &in_flight_fences[frame_index]);
        uint32_t image_index;
        vkAcquireNextImageKHR(device, swapchain, UINT64_MAX, present_complete_semaphores[frame_index], NULL, &image_index);
        record_command_buffer(command_buffers[frame_index], images, views, image_index, extent, graphics_pipeline, &viewport, &scissor, &vertex_buffer);
        vkQueueWaitIdle(queue);
        VkPipelineStageFlags wait_destination_stage_mask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        VkSubmitInfo submit_info = {
            .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
            .pNext = NULL,
            .waitSemaphoreCount = 1,
            .pWaitSemaphores = &present_complete_semaphores[frame_index],
            .pWaitDstStageMask = &wait_destination_stage_mask,
            .commandBufferCount = 1,
            .pCommandBuffers = &command_buffers[frame_index],
            .signalSemaphoreCount = 1,
            .pSignalSemaphores = &render_finished_semaphores[frame_index]
        };
        vkQueueSubmit(queue, 1, &submit_info, in_flight_fences[frame_index]);
        VkPresentInfoKHR present_info = {
            .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
            .pNext = NULL,
            .waitSemaphoreCount = 1,
            .pWaitSemaphores = &render_finished_semaphores[frame_index],
            .swapchainCount = 1,
            .pSwapchains = &swapchain,
            .pImageIndices = &image_index
        };
        vkQueuePresentKHR(queue, &present_info);
        frame_index = (frame_index + 1) % MAX_FRAMES_IN_FLIGHT;
    }
    vkDeviceWaitIdle(device);

    result = EXIT_SUCCESS;

    for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i)
    {
        vkDestroyFence(device, in_flight_fences[i], NULL);
        vkDestroySemaphore(device, render_finished_semaphores[i], NULL);
        vkDestroySemaphore(device, present_complete_semaphores[i], NULL);
    }
    vkFreeCommandBuffers(device, command_pool, 2, command_buffers);
    vkDestroyCommandPool(device, command_pool, NULL);
    vkDestroyPipeline(device, graphics_pipeline, NULL);
    vkDestroyPipelineLayout(device, pipeline_layout, NULL);
    vkFreeMemory(device, vertex_memory, NULL);
    vkDestroyBuffer(device, vertex_buffer, NULL);
    for (uint32_t i = 0; i < img_count; ++i)
    {
        vkDestroyImageView(device, views[i], NULL);
    }
    vkDestroyShaderModule(device, shader_module, NULL);
    free(shader_buf);
    free(views);
    free(images);
    vkDestroySwapchainKHR(device, swapchain, NULL);
    free(formats);
    SDL_Vulkan_DestroySurface(instance, surface, NULL);
    vkDestroyDevice(device, NULL);
    free(queue_props);
    free(phys_devices);
    vkDestroyDebugUtilsMessengerEXT(instance, messenger, NULL);
    vkDestroyInstance(instance, NULL);
    application_destroy(&application);
    return result;
}
