#include <stdint.h>
#include <stdio.h>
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
// #include <vulkan/vk_platform.h>
// #include <vulkan/vulkan_core.h>

static VKAPI_ATTR VkBool32 VKAPI_CALL debug_callback(
    VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
    VkDebugUtilsMessageTypeFlagsEXT messageTypes,
    const VkDebugUtilsMessengerCallbackDataEXT *pCallbackData,
    void *pUserData
)
{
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

    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS);
    SDL_Vulkan_LoadLibrary(NULL);
    SDL_Window *window = SDL_CreateWindow(
        "Learn Vulkan", 800, 600, SDL_WINDOW_VULKAN
    );

    volkInitialize();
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

    VkPhysicalDeviceVulkan11Features f11 = {0};
    f11.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES;

    VkPhysicalDeviceFeatures2 features2;
    features2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    features2.pNext = &f11;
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
    if (!SDL_Vulkan_CreateSurface(window, instance, NULL, &surface))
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

    for (uint32_t i = 0; i < formats_num; ++i)
    {
        // printf("%d\n", formats[i].format);
    }

    VkExtent2D extent = capab.currentExtent;
    if (extent.width == UINT32_MAX)
    {

    }
    int width, height;
    SDL_GetWindowSize(window, &width, &height);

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
    VkPipelineVertexInputStateCreateInfo vertex_input_info;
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
    VkPipelineRenderingCreateInfo rendering_ci = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
        .pNext = NULL,
        .colorAttachmentCount = 1,
        .pColorAttachmentFormats = &format
    };

    // VkGraphicsPipelineCreateInfo pipeline_ci = {
    //     .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
    //     .pNext = &rendering_ci,
    //     .flags = 0,
    //     .stageCount = 2,
    //     .pStages = shader_stages,
    //     .pVertexInputState = &vertex_input_info,
    //     .pInputAssemblyState = &input_assembly,
    //     .pTessellationState = NULL,
    //     .pViewportState = &viewport_state_ci
    // }

    bool quit = false;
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
    }

    result = EXIT_SUCCESS;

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
    SDL_DestroyWindow(window);
    SDL_Vulkan_UnloadLibrary();
    SDL_Quit();
    return result;
}
