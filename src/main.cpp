#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <vector>

#include <cstdint>
#include <fstream>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define VOLK_IMPLEMENTATION
#include <Volk/volk.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include<stb_image_write.h>

#define WIDTH 3200
#define HEIGHT 2400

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

  VkBuffer buffer;
  uint32_t bufferSize = sizeof(glm::vec4) * WIDTH * HEIGHT;
  VkBufferCreateInfo bufferCreateInfo = {};
  bufferCreateInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
  bufferCreateInfo.size= bufferSize;
  bufferCreateInfo.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
  bufferCreateInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE; // exclusive to a single familly queue
  
  if(vkCreateBuffer(device, &bufferCreateInfo, NULL, &buffer) != VK_SUCCESS){
      printf("buffer creation failed\n");
      return EXIT_FAILURE;
  }

  VkMemoryRequirements memoryRequirements = {0};
  vkGetBufferMemoryRequirements(device, buffer, &memoryRequirements);

  VkPhysicalDeviceMemoryProperties memoryProps = {0};
  vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memoryProps);
 
  uint32_t memoryTypeIndex;

  for(uint32_t i = 0; i< memoryProps.memoryTypeCount; i++ ){
    if(!(memoryRequirements.memoryTypeBits & (1<<i))) continue;
    
    uint32_t propertyFlags = memoryProps.memoryTypes[i].propertyFlags; 
    if(!(propertyFlags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) continue;
    if(!(propertyFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)) continue;
      memoryTypeIndex = i;
      break;
  }

  VkMemoryAllocateInfo allocateInfo = {
    .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
    .allocationSize = memoryRequirements.size,
    .memoryTypeIndex = memoryTypeIndex
  };

  
  VkDeviceMemory memory = {};
  if(vkAllocateMemory(device, &allocateInfo ,NULL, &memory)!= VK_SUCCESS){
    printf("buffer memory allocation failed\n");
    return EXIT_FAILURE;
  }

  if(vkBindBufferMemory(device, buffer, memory, 0) != VK_SUCCESS){
    printf("buffer memory binding failed\n");
    return EXIT_FAILURE;
  }
  
  VkDescriptorSetLayout descriptorSetLayout;
  
  VkDescriptorSetLayoutBinding descriptorSetLayoutBinding = {
    .binding = 0,
    .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
    .descriptorCount = 1,
    .stageFlags= VK_SHADER_STAGE_COMPUTE_BIT 
  };

  VkDescriptorSetLayoutCreateInfo descriptorSetLayoutCreateInfo = {
    .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, 
    .bindingCount = 1,
    .pBindings = &descriptorSetLayoutBinding,
  };

  if(vkCreateDescriptorSetLayout(device, &descriptorSetLayoutCreateInfo, NULL, &descriptorSetLayout) != VK_SUCCESS){
   printf("Descriptor set layout creation failed\n"); 
   return EXIT_FAILURE;
  }

  VkDescriptorPool descriptorPool;

  VkDescriptorPoolSize descriptorPoolSize {
    .type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
    .descriptorCount = 1
  };
  
  VkDescriptorPoolCreateInfo descriptorPoolCreateInfo{
    .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
    .maxSets = 1,
    .poolSizeCount = 1,
    .pPoolSizes = &descriptorPoolSize
  };

  if (vkCreateDescriptorPool (device, &descriptorPoolCreateInfo, NULL, &descriptorPool) != VK_SUCCESS){
    printf("Descriptor Pool Creation Failed\n");
    return EXIT_FAILURE;
  }

  VkDescriptorSetAllocateInfo descriptorSetAllocateInfo{
    .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
    .descriptorPool = descriptorPool,
    .descriptorSetCount = 1,
    .pSetLayouts = &descriptorSetLayout,
  };
  
  VkDescriptorSet descriptorSet;
  if (vkAllocateDescriptorSets(device, &descriptorSetAllocateInfo, &descriptorSet) != VK_SUCCESS ){
    printf("Descriptor Set Allocation Failed\n");
    return EXIT_FAILURE;
  }

  VkDescriptorBufferInfo descriptorBufferInfo {
    .buffer = buffer,
    .offset = 0,
    .range = bufferSize
  };

  VkWriteDescriptorSet writeDescriptorSet {
    .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
    .dstSet = descriptorSet,
    .dstBinding = 0,
    .descriptorCount = 1,
    .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
    .pBufferInfo = &descriptorBufferInfo
  };
  
  vkUpdateDescriptorSets (device, 1, &writeDescriptorSet, 0, NULL);

  //Pipeline
  VkPipeline pipeline;
  VkShaderModule shaderModule;
  VkPipelineLayout pipelineLayout;
  
  {
    std::ifstream file("build/main.spv", std::ios::binary |  std::ios::ate);
    if (!file) return EXIT_FAILURE;
    
    uint32_t fileLength = file.tellg();
    file.seekg(0);
    
   // printf("fileLenght :  %d \n", fileLength);

    std::vector<uint32_t> code(fileLength / sizeof(uint32_t));

    file.read(reinterpret_cast<char*>(code.data()), fileLength); 

    VkShaderModuleCreateInfo shaderModuelCreateInfo {
      .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
      .codeSize = fileLength,
      .pCode = code.data()
    };
    
    if(vkCreateShaderModule(device, &shaderModuelCreateInfo, NULL, &shaderModule) != VK_SUCCESS){
     printf("Sahder Module Creation Failed\n"); 
     return EXIT_FAILURE;
    }

    VkPipelineShaderStageCreateInfo shaderStageCreateInfo = {};
    shaderStageCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    shaderStageCreateInfo.stage = VK_SHADER_STAGE_COMPUTE_BIT;
    shaderStageCreateInfo.module = shaderModule;
    shaderStageCreateInfo.pName = "main";
    
    VkPipelineLayoutCreateInfo pipelineLayoutCreateInfo = {};
    pipelineLayoutCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutCreateInfo.setLayoutCount = 1;
    pipelineLayoutCreateInfo.pSetLayouts = &descriptorSetLayout; 
   
    if(vkCreatePipelineLayout(device, &pipelineLayoutCreateInfo, NULL, &pipelineLayout) != VK_SUCCESS){
      printf("Pipeline Layout Creation Failed\n");
      return EXIT_FAILURE;
    }

    VkComputePipelineCreateInfo pipelineCreateInfo = {};
    pipelineCreateInfo.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
    pipelineCreateInfo.stage = shaderStageCreateInfo;
    pipelineCreateInfo.layout = pipelineLayout;

    if (vkCreateComputePipelines(device, VK_NULL_HANDLE, 1, &pipelineCreateInfo, NULL, &pipeline)!= VK_SUCCESS){
      printf("Compute Pipeline Creation Failed\n");
      return EXIT_FAILURE;
    }
  }
  
  // command buffer
  VkCommandBuffer commandBuffer;
  VkCommandPool commandPool = VK_NULL_HANDLE;

  {

    VkCommandPoolCreateInfo commandPoolCreatInfo {
      .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
      .flags = 0, 
      .queueFamilyIndex = computeQueueFamilyIndex,
    };

    if(vkCreateCommandPool(device, &commandPoolCreatInfo, NULL, &commandPool) != VK_SUCCESS){
      printf("Command pool Creation Failed \n");
      return EXIT_FAILURE;
    }
      
      VkCommandBufferAllocateInfo commandBufferAllocateInfo = {};
      commandBufferAllocateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
      commandBufferAllocateInfo.commandPool = commandPool;  
      commandBufferAllocateInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
      commandBufferAllocateInfo.commandBufferCount = 1;  

      if(vkAllocateCommandBuffers(device, &commandBufferAllocateInfo, &commandBuffer) != VK_SUCCESS){
        printf("Command Buffer Allocation Failed\n");
        return EXIT_FAILURE;
      } 
      
      VkCommandBufferBeginInfo beginInfo = {};
      beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
      beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; // only submitted and used once in this app.
     
      if(vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS){
        printf("Command cuffer Recording failed\n");
        return EXIT_FAILURE;
     }

  }

    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, pipelineLayout, 0, 1, &descriptorSet, 0, NULL);

    /*
    Calling vkCmdDispatch basically starts the compute pipeline, and executes the compute shader.
    The number of workgroups is specified in the arguments.
    */
    const int WORKGROUP_SIZE = 32; 
    vkCmdDispatch(commandBuffer, (uint32_t)ceil(WIDTH / float(WORKGROUP_SIZE)), (uint32_t)ceil(HEIGHT / float(WORKGROUP_SIZE)), 1);

    if(vkEndCommandBuffer(commandBuffer) != VK_SUCCESS){
      printf ("Error : vkEndCommandBuffer\n");
      return EXIT_FAILURE;
    }
    
    // Run command buffer
    {
      VkSubmitInfo submitInfo = {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .commandBufferCount = 1,
        .pCommandBuffers = &commandBuffer, 
      };
      
      VkFence fence;
      VkFenceCreateInfo fenceCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
        .flags = 0
      };
      
      if(vkCreateFence(device, &fenceCreateInfo, NULL, &fence) != VK_SUCCESS){
        printf("Fence Creation Failed\n");
        return EXIT_FAILURE;
      }

      if(vkQueueSubmit(computeQueue, 1, &submitInfo, fence)){
          printf("Queue submisson Failed\n");
          return EXIT_FAILURE;
      }
     
      // We will not be sure that the command has finished executing, so we wait for the fence to be signaled.
      if(vkWaitForFences(device, 1, &fence, VK_TRUE, 100000000000)){
        printf("Eroor : vkWaitForFences\n");
      }

      vkDestroyFence(device, fence, NULL);
    }

    // Save image 
    {
        void* mappedMemory = NULL;
        // Map the buffer memory, so that we can read from it on the CPU.
        vkMapMemory(device, memory, 0, bufferSize, 0, &mappedMemory);
        glm::vec4* pmappedMemory = (glm::vec4 *)mappedMemory;

        // Get the color data from the buffer, and cast it to bytes.
        std::vector<unsigned char> image;
        image.reserve(WIDTH * HEIGHT * 4);
        for (int i = 0; i < WIDTH*HEIGHT; i++) {
            image.push_back((unsigned char)(255.0f * (pmappedMemory[i].x)));
            image.push_back((unsigned char)(255.0f * (pmappedMemory[i].y)));
            image.push_back((unsigned char)(255.0f * (pmappedMemory[i].z)));
            image.push_back((unsigned char)(255.0f * (pmappedMemory[i].w)));
        }
        // Done reading, so unmap.
        vkUnmapMemory(device, memory);

        int success = stbi_write_png("output.png", WIDTH, HEIGHT, 4,  image.data(), WIDTH*4);

        if(success){
          printf("output.png saved successfully\n");
        }else{
          printf("Error Saving the image\n");
        }
    }

  return 0;
}


