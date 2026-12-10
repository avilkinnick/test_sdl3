#include <volk.h>

#include "test_sdl3/Application.h"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_video.h>
#include <SDL3/SDL_vulkan.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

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

    application->vk_instance_extension_count = 0;
    free(application->vk_instance_extensions);
    application->vk_instance_extensions = NULL;

    application->vk_instance_layer_count = 0;
    free(application->vk_instance_layers);
    application->vk_instance_layers = NULL;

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
