#ifndef TEST_SDL3_APPLICATION_H
#define TEST_SDL3_APPLICATION_H

#include <volk.h>

#include <stdbool.h>
#include <stdint.h>

#define TEST_SDL3_DEBUG

typedef struct SDL_Window SDL_Window;
typedef char VkExtensionName[VK_MAX_EXTENSION_NAME_SIZE];
typedef char VkLayerName[VK_MAX_EXTENSION_NAME_SIZE];

typedef struct Application
{
    bool is_vulkan_loader_library_loaded;
    SDL_Window *window;

    VkLayerName *vk_available_instance_layer_names;
    uint32_t vk_available_instance_layer_count;
    VkExtensionName *vk_available_instance_extension_names;
    uint32_t vk_available_instance_extension_count;

    VkLayerName *vk_required_instance_layer_names;
    uint32_t vk_required_instance_layer_count;
    VkExtensionName *vk_required_instance_extension_names;
    uint32_t vk_required_instance_extension_count;

    VkLayerName *vk_enabled_instance_layer_names;
    uint32_t vk_enabled_instance_layer_count;
    VkExtensionName *vk_enabled_instance_extension_names;
    uint32_t vk_enabled_instance_extension_count;
    VkLayerName *vk_extension_providers;

    VkInstance vk_instance;
#ifdef TEST_SDL3_DEBUG
    VkDebugUtilsMessengerEXT vk_debug_messenger;
#endif

    VkPhysicalDevice *vk_physical_devices;
    uint32_t vk_physical_device_count;
    VkPhysicalDevice vk_physical_device;
} Application;

bool application_init(Application *const application);

void application_destroy(Application *const application);

#endif // TEST_SDL3_APPLICATION_H
