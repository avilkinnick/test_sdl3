#include <volk.h>

#include "test_sdl3/Application.h"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_video.h>
#include <SDL3/SDL_vulkan.h>

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool application_get_available_vulkan_instance_layer_names(
    Application *const application
);

bool application_init(Application *const application)
{
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS))
    {
        fputs("Failed to initialize SDL\n", stderr);
        fprintf(stderr, "SDL error: %s\n", SDL_GetError());
        application_destroy(application);
        return false;
    }

    if (!SDL_Vulkan_LoadLibrary(NULL))
    {
        fputs("Failed to load Vulkan loader library\n", stderr);
        fprintf(stderr, "SDL error: %s\n", SDL_GetError());
        application_destroy(application);
        return false;
    }

    application->window = SDL_CreateWindow(
        "Test SDL3",
        800,
        600,
        SDL_WINDOW_VULKAN
    );
    if (application->window == NULL)
    {
        fputs("Failed to create window\n", stderr);
        fprintf(stderr, "SDL error: %s\n", SDL_GetError());
        application_destroy(application);
        return false;
    }

    if (volkInitialize() != VK_SUCCESS)
    {
        fputs("Failed to initialize volk\n", stderr);
        application_destroy(application);
        return false;
    }

    if (!application_get_available_vulkan_instance_layer_names(application))
    {
        application_destroy(application);
        return false;
    }

    puts("Available Vulkan instance layers:");
    for (
        uint32_t i = 0;
        i < application->vk_available_instance_layer_count;
        ++i
    )
    {
        printf(
            "    %s\n",
            application->vk_available_instance_layer_names[i]
        );
    }

    return true;
}

void application_destroy(Application *const application)
{
    application->vk_physical_device = VK_NULL_HANDLE;
    application->vk_physical_device_count = 0;
    free(application->vk_physical_devices);
    application->vk_physical_devices = NULL;

#ifdef TEST_SDL3_DEBUG
    if (vkDestroyDebugUtilsMessengerEXT != NULL)
    {
        vkDestroyDebugUtilsMessengerEXT(
            application->vk_instance,
            application->vk_debug_messenger,
            NULL
        );
        application->vk_debug_messenger = VK_NULL_HANDLE;
    }
#endif

    if (vkDestroyInstance != NULL)
    {
        vkDestroyInstance(application->vk_instance, NULL);
        application->vk_instance = VK_NULL_HANDLE;
    }

    application->vk_enabled_instance_extension_count = 0;
    free(application->vk_enabled_instance_extension_names);
    application->vk_enabled_instance_extension_names = NULL;

    application->vk_enabled_instance_layer_count = 0;
    free(application->vk_enabled_instance_layer_names);
    application->vk_enabled_instance_layer_names = NULL;

    application->vk_required_instance_extension_count = 0;
    free(application->vk_required_instance_extension_names);
    application->vk_required_instance_extension_names = NULL;

    application->vk_required_instance_layer_count = 0;
    free(application->vk_required_instance_layer_names);
    application->vk_required_instance_layer_names = NULL;

    application->vk_available_instance_extension_count = 0;
    free(application->vk_available_instance_extension_names);
    application->vk_available_instance_extension_names = NULL;

    application->vk_available_instance_layer_count = 0;
    free(application->vk_available_instance_layer_names);
    application->vk_available_instance_layer_names = NULL;

    if (application->window != NULL)
    {
        SDL_DestroyWindow(application->window);
        application->window = NULL;
    }

    if (application->is_vulkan_loader_library_loaded)
    {
        SDL_Vulkan_UnloadLibrary();
        application->is_vulkan_loader_library_loaded = false;
    }

    SDL_Quit();
}

bool application_get_available_vulkan_instance_layer_names(
    Application *const application
)
{
    bool result = false;

    uint32_t layer_count = 0;
    VkLayerProperties *layer_properties = NULL;
    VkLayerName **const available_layer_names =
        &application->vk_available_instance_layer_names;

    assert(*available_layer_names == NULL);
    assert(application->vk_available_instance_layer_count == 0);

    vkEnumerateInstanceLayerProperties(
        &layer_count,
        NULL
    );

    if (layer_count == 0)
    {
        puts("Could not find Vulkan layers");
        result = true;
        goto cleanup;
    }

    layer_properties = malloc(sizeof(VkLayerProperties) * layer_count);
    if (layer_properties == NULL)
    {
        fputs(
            "Failed to allocate memory for "
                "Vulkan instance layer properties\n",
            stderr
        );
        goto cleanup;
    }

    vkEnumerateInstanceLayerProperties(
        &layer_count,
        layer_properties
    );

    *available_layer_names = malloc(sizeof(VkLayerName) * layer_count);
    if (*available_layer_names == NULL)
    {
        fputs(
            "Failed to allocate memory for Vulkan instance layer names\n",
            stderr
        );
        goto cleanup;
    }

    for (uint32_t i = 0; i < layer_count; ++i)
    {
        strncpy(
            (*available_layer_names)[i],
            layer_properties[i].layerName,
            VK_MAX_EXTENSION_NAME_SIZE
        );
    }

    application->vk_available_instance_layer_count = layer_count;

    result = true;

cleanup:
    free(layer_properties);
    layer_properties = NULL;

    return result;
}
