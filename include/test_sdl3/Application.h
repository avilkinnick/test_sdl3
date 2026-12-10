#ifndef TEST_SDL3_APPLICATION_H
#define TEST_SDL3_APPLICATION_H

#include <volk.h>

#include <stdbool.h>
#include <stdint.h>

#define TEST_SDL3_DEBUG

typedef struct SDL_Window SDL_Window;

typedef struct Application
{
    bool is_vulkan_loader_library_loaded;
    SDL_Window *window;

    char (*vk_available_instance_layers)[VK_MAX_EXTENSION_NAME_SIZE];
    uint32_t vk_available_instance_layer_count;
    char (*vk_available_instance_extensions)[VK_MAX_EXTENSION_NAME_SIZE];
    uint32_t vk_available_instance_extension_count;

    char (*vk_required_instance_layers)[VK_MAX_EXTENSION_NAME_SIZE];
    uint32_t vk_required_instance_layer_count;
    char (*vk_required_instance_extensions)[VK_MAX_EXTENSION_NAME_SIZE];
    uint32_t vk_required_instance_extension_count;

    char (*vk_enabled_instance_layers)[VK_MAX_EXTENSION_NAME_SIZE];
    uint32_t vk_enabled_instance_layer_count;
    char (*vk_enabled_instance_extensions)[VK_MAX_EXTENSION_NAME_SIZE];
    uint32_t vk_enabled_instance_extension_count;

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
