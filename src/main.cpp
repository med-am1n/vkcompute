#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <cassert>
#include <cstddef>
#include <vector>

#define VOLK_IMPLEMENTATION
#include <Volk/volk.h>

#define VMA_IMPLEMENTATION
#include <vma/vk_mem_alloc.h>

#include <cstdlib>

int main() {

    printf("hello, world!\n");


    if(volkInitialize()!= VK_SUCCESS){
      printf("volk initialization failed: system or gpu don't support vulkan\n");
      return EXIT_FAILURE;
    }

    if (!SDL_Init(SDL_INIT_VIDEO)) {
      std::printf("SDL initialization failed: %s\n", SDL_GetError());
      return EXIT_FAILURE;
    }

    VkApplicationInfo appInfo{
      .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
      .pApplicationName = "vkcompute",
      .apiVersion = VK_API_VERSION_1_4,
    };
     
    uint32_t instExtCount;
    const char *const *extensions = SDL_Vulkan_GetInstanceExtensions(&instExtCount);
    
    std::vector<const char *> requestedLayers{"VK_LAYER_KHRONOS_validation"};
    VkInstanceCreateInfo instanceInfo{
      .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
      .pApplicationInfo = &appInfo,
      .enabledLayerCount = static_cast<uint32_t>(requestedLayers.size()),
      .ppEnabledLayerNames = requestedLayers.data(),
      .enabledExtensionCount = instExtCount,
      .ppEnabledExtensionNames = extensions,
    };

    VkInstance vulkanInstance = VK_NULL_HANDLE;
    if(vkCreateInstance(&instanceInfo, NULL, &vulkanInstance)!= VK_SUCCESS){
      printf("Instance creation failed!\n");
      return EXIT_FAILURE;
    }
    
    volkLoadInstance(vulkanInstance); 
    printf("Vulkan instance created succefully\n");
    
    uint32_t physicalDeviceCount;
    vkEnumeratePhysicalDevices(vulkanInstance, &physicalDeviceCount, NULL);
    assert(physicalDeviceCount == 1);
    VkPhysicalDevice physicalDevice;
    vkEnumeratePhysicalDevices(vulkanInstance, &physicalDeviceCount, &physicalDevice);
    
    VkPhysicalDeviceProperties deviceProperties {};
    vkGetPhysicalDeviceProperties(physicalDevice, &deviceProperties);
    printf("device name : %s\n", deviceProperties.deviceName);
    
    uint32_t queueFamilyCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, NULL);
    std::vector<VkQueueFamilyProperties> queueFamilies (queueFamilyCount); 
    vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, &queueFamilies[0]);

    unsigned int i=0;
    uint32_t computeQueueFamilyIndex;
    for(const auto  &queueFamily :queueFamilies)
    {
      if(queueFamily.queueFlags & VK_QUEUE_COMPUTE_BIT){
        computeQueueFamilyIndex = i;
       break; 
      }
      i++;
    }
    printf("computeQueueFamilyIndex: %u, queue count: %u\n", computeQueueFamilyIndex, queueFamilies[computeQueueFamilyIndex].queueCount);

    float queuePriority = 1.0f;
    VkDeviceQueueCreateInfo queueCreateInfo{
      .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
      .queueFamilyIndex = computeQueueFamilyIndex,
      .queueCount = 1,
      .pQueuePriorities = &queuePriority,   
    };
  
  VkPhysicalDeviceFeatures features {};

  VkDeviceCreateInfo deviceInfo {};
    deviceInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    deviceInfo.queueCreateInfoCount = 1;
    deviceInfo.pQueueCreateInfos = &queueCreateInfo;
    deviceInfo.pEnabledFeatures = &features;
  
  VkDevice device = VK_NULL_HANDLE;
  
  if( vkCreateDevice(physicalDevice, &deviceInfo, NULL, &device ) != VK_SUCCESS ){
   printf("device creation failed"); 
   return EXIT_FAILURE;
  }

  VkQueue computeQueue = VK_NULL_HANDLE;
  vkGetDeviceQueue(device, computeQueueFamilyIndex, 0, &computeQueue);
  printf("compute_queue = %p\n", computeQueue); 

  return 0;
}


