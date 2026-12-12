#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <cglm/cglm.h>

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define MAX_FRAMES_IN_FLIGHT 2U
#define CFG_MAX_STR_LEN 32
#define VertCount 36U

typedef struct vertT {
    vec3 pos; vec3 color;
} Vertex;

typedef struct UniformT{
    mat4 model;
    mat4 view;
    mat4 proj;
} Uniform;

typedef struct Camera{
    vec3 pos;
    vec3 front;
    vec3 up;
} Camera;

typedef struct LibsDataT {
    // 4 bytes
    uint32_t scImgc; uint32_t countUniqueQueues;
    // 8 bytes
    GLFWwindow* win; VkInstance instance; VkSurfaceKHR surface;
    VkPhysicalDevice physDev; VkDevice dev;
    uint32_t queueFamiliesId[2]; VkQueue gfxQueue; VkQueue presQueue; VkSurfaceFormatKHR surfFormat;
    VkImageView *imgViews;  VkExtent2D imgExtent; VkSwapchainKHR swapchain; VkFramebuffer *FrameBuffer;
    VkRenderPass RenderPass; VkPipeline pipeline; VkPipelineLayout pipelineLayout; VkCommandPool CommandPool;
    VkImage depthImg; VkDeviceMemory depthMem; VkImageView depthView; VkBuffer vertBuff; VkDeviceMemory vertMem;
    VkDescriptorSetLayout descLayout; VkDescriptorPool descPool;
    // 16 bytes
    VkSemaphore imgAvailible[MAX_FRAMES_IN_FLIGHT]; VkSemaphore renderFinished[MAX_FRAMES_IN_FLIGHT];
    VkFence fences[MAX_FRAMES_IN_FLIGHT]; VkCommandBuffer CommandBuffers[MAX_FRAMES_IN_FLIGHT];
    VkBuffer uniformBuf[MAX_FRAMES_IN_FLIGHT]; VkDeviceMemory uniforMem[MAX_FRAMES_IN_FLIGHT];
    void* uniformMap[MAX_FRAMES_IN_FLIGHT]; VkDescriptorSet descSets[MAX_FRAMES_IN_FLIGHT];
    // >16
    VkSurfaceCapabilitiesKHR surfCap;
} LibsData;

typedef struct AnsConfigT {
    int WinWidth;
    int WinHeight;
    uint32_t VkVersion;
    int GpuId;
    VkPresentModeKHR Vsync;
} AnsConfig;

static Vertex verts[VertCount] = {
    {{-1,-1, 1}, {1,0,0}}, {{ 1,-1, 1}, {1,0,0}}, {{ 1, 1, 1}, {1,0,0}},
    {{-1,-1, 1}, {1,0,0}}, {{ 1, 1, 1}, {1,0,0}}, {{-1, 1, 1}, {1,0,0}},

    {{ 1,-1,-1}, {0,1,0}}, {{-1,-1,-1}, {0,1,0}}, {{-1, 1,-1}, {0,1,0}},
    {{ 1,-1,-1}, {0,1,0}}, {{-1, 1,-1}, {0,1,0}}, {{ 1, 1,-1}, {0,1,0}},

    {{-1,-1,-1}, {0,0,1}}, {{-1,-1, 1}, {0,0,1}}, {{-1, 1, 1}, {0,0,1}},
    {{-1,-1,-1}, {0,0,1}}, {{-1, 1, 1}, {0,0,1}}, {{-1, 1,-1}, {0,0,1}},

    {{ 1,-1, 1}, {1,1,0}}, {{ 1,-1,-1}, {1,1,0}}, {{ 1, 1,-1}, {1,1,0}},
    {{ 1,-1, 1}, {1,1,0}}, {{ 1, 1,-1}, {1,1,0}}, {{ 1, 1, 1}, {1,1,0}},

    {{-1, 1, 1}, {0,1,1}}, {{ 1, 1, 1}, {0,1,1}}, {{ 1, 1,-1}, {0,1,1}},
    {{-1, 1, 1}, {0,1,1}}, {{ 1, 1,-1}, {0,1,1}}, {{-1, 1,-1}, {0,1,1}},

    {{-1,-1,-1}, {1,0,1}}, {{ 1,-1,-1}, {1,0,1}}, {{ 1,-1, 1}, {1,0,1}},
    {{-1,-1,-1}, {1,0,1}}, {{ 1,-1, 1}, {1,0,1}}, {{-1,-1, 1}, {1,0,1}},
};

#ifdef DEBUG
static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
    VkDebugUtilsMessageTypeFlagsEXT messageType,
    const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData, void* pUserData) {
        fprintf(stderr, "validation layer: %s\n", pCallbackData->pMessage);
        return VK_FALSE;
}
VkDebugUtilsMessengerEXT debugMessenger;

const char** ansGetRequiredInstanceExtensions(uint32_t* countExt){
    const char** winExt = glfwGetRequiredInstanceExtensions(countExt);
    const char** InstanceExtns = malloc(*countExt * 8 + 8);
    for (uint32_t i = 0; i < *countExt; i++)
        InstanceExtns[i] = winExt[i];
    InstanceExtns[*countExt] = "VK_EXT_debug_utils";
    *countExt += 1;
    return InstanceExtns;
}
#endif

int AnsMkWinInstSurf(LibsData *ld, AnsConfig *ansCfg){
    int exitCode = glfwInit();
    if (!exitCode){
        fputs("[Error] glfwInit", stderr);
        return 9;
    }
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    ld->win = glfwCreateWindow(ansCfg->WinWidth, ansCfg->WinHeight, "AnySpace Engine Demo", NULL, NULL);

    uint32_t countExt; const char** InstanceExtns = 
    #ifdef DEBUG
        ansGetRequiredInstanceExtensions(&countExt);
    #else
        glfwGetRequiredInstanceExtensions(&countExt);
    #endif
    //for (uint32_t i = 0; i < countExt; i++)
        //puts(InstanceExtns[i]);

    VkResult result;
    VkApplicationInfo appInfo = {0};
        appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        appInfo.pApplicationName = "Early development demo";
        appInfo.applicationVersion = VK_MAKE_VERSION(0, 0, 1);
        appInfo.pEngineName = "AnySpace";
        appInfo.engineVersion = VK_MAKE_VERSION(0, 0, 1);
        appInfo.apiVersion = ansCfg->VkVersion;

    VkInstanceCreateInfo createInfo = {0};
        createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        createInfo.pApplicationInfo = &appInfo;
        createInfo.enabledExtensionCount = countExt;
        createInfo.ppEnabledExtensionNames = InstanceExtns;

    #ifdef DEBUG
        createInfo.enabledLayerCount = 1;
        const char* layers[] = {"VK_LAYER_KHRONOS_validation"};
        createInfo.ppEnabledLayerNames = layers;
    
        VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo = {0};
            debugCreateInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
            debugCreateInfo.messageSeverity =
                //VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
                VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
            debugCreateInfo.messageType =
                VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
        debugCreateInfo.pfnUserCallback = debugCallback;
        createInfo.pNext = &debugCreateInfo;
    #endif
    result = vkCreateInstance(&createInfo, NULL, &ld->instance);
    if (result){
        fputs("[Error] CreateInstance\n", stderr);
        return 20;
    }
    #ifdef DEBUG
        PFN_vkCreateDebugUtilsMessengerEXT CreateDebugUtilsMessengerEXT =
            (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
            ld->instance, "vkCreateDebugUtilsMessengerEXT");
        if (!CreateDebugUtilsMessengerEXT) {
            fputs("[Error] Not loaded: vkCreateDebugUtilsMessengerEXT\n", stderr);
            return VK_ERROR_EXTENSION_NOT_PRESENT;
        }
        result = CreateDebugUtilsMessengerEXT(ld->instance, &debugCreateInfo, NULL, &debugMessenger);
        if (result){
            fputs("[Error] CreateDebugUtilsMessengerEXT\n", stderr);
            return 13;}
        free(InstanceExtns);
    #endif

    result = glfwCreateWindowSurface(ld->instance, ld->win, NULL, &ld->surface);
    if (result){
        fputs("[Error] CreateWindowSurface\n", stderr);
        return 25; }
    return 0;
}

int AnsDevInit(LibsData *ld, int GpuId){
#ifdef oldGpuSearch
    uint32_t devCount = 1;
    VkResult result = vkEnumeratePhysicalDevices(ld->instance, &devCount, &ld->physDev);
    if (result){
        fputs("[Error] EnumeratePhysicalDevices\n", stderr);
        return 3;
    }
#else
    uint32_t devCount;
    VkResult result = vkEnumeratePhysicalDevices(ld->instance, &devCount, NULL);
    if ((result != VK_SUCCESS && result != VK_INCOMPLETE) || !devCount) {
        fprintf(stderr, "[Error] EnumeratePhysicalDevices\n");
        return 4;
    }
    VkPhysicalDevice *devices = malloc(devCount * sizeof(VkPhysicalDevice));
    result = vkEnumeratePhysicalDevices(ld->instance, &devCount, devices);
    if ((result != VK_SUCCESS && result != VK_INCOMPLETE) || !devices) {
        free(devices);
        fprintf(stderr, "[Error] EnumeratePhysicalDevices + malloc\n");
        return 4;
    }
    ld->physDev = devices[GpuId];
    free(devices);
#endif
    uint32_t queueFamilyCount;
    vkGetPhysicalDeviceQueueFamilyProperties(ld->physDev, &queueFamilyCount, NULL);
    VkQueueFamilyProperties *queueFamilies = malloc(queueFamilyCount * sizeof(VkQueueFamilyProperties));
    vkGetPhysicalDeviceQueueFamilyProperties(ld->physDev, &queueFamilyCount, queueFamilies);

    // 0 - gfx, 1 - pres
    ld->queueFamiliesId[0] = UINT32_MAX; ld->queueFamiliesId[1] = UINT32_MAX; 
    for (uint32_t i = 0; i < queueFamilyCount; i++) {
        VkQueueFamilyProperties queueFamily = queueFamilies[i];
        VkBool32 presentSuppuort;
        result = vkGetPhysicalDeviceSurfaceSupportKHR(ld->physDev, i, ld->surface, &presentSuppuort);
        if (result){
            fputs("[Error] GetPhysicalDeviceSurfaceSupport\n", stderr);
            free(queueFamilies);
            return 11;
        }
        if (presentSuppuort)
            ld->queueFamiliesId[1] = i;
        if (queueFamily.queueFlags & VK_QUEUE_GRAPHICS_BIT)
            ld->queueFamiliesId[0] = i;
        if (ld->queueFamiliesId[0] != UINT32_MAX && ld->queueFamiliesId[1] != UINT32_MAX) break;
    }
    
    free(queueFamilies);

    ld->countUniqueQueues = 2;
    if (ld->queueFamiliesId[0] == UINT32_MAX || ld->queueFamiliesId[1] == UINT32_MAX){
        fputs("[Error] Queue not found\n", stderr);
        return 8;
    }
    if (ld->queueFamiliesId[0] == ld->queueFamiliesId[1]){
        ld->countUniqueQueues = 1;
    }

    VkPhysicalDeviceFeatures devFeatures = {0};
    const float queuePriority = 1.0f;

    VkDeviceQueueCreateInfo *queueInfos = calloc(ld->countUniqueQueues ,sizeof(VkDeviceQueueCreateInfo));
        queueInfos[0].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queueInfos[0].queueCount = 1;
        queueInfos[0].queueFamilyIndex = ld->queueFamiliesId[0];
        queueInfos[0].pQueuePriorities = &queuePriority;
    if (ld->countUniqueQueues == 2){
        queueInfos[1].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queueInfos[1].queueCount = 1;
        queueInfos[1].queueFamilyIndex = ld->queueFamiliesId[1];
        queueInfos[1].pQueuePriorities = &queuePriority; }

    const char* devExt[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};

    VkDeviceCreateInfo devInfo = {0};
        devInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        devInfo.enabledExtensionCount = 1;
        devInfo.ppEnabledExtensionNames = devExt;
        devInfo.pEnabledFeatures = &devFeatures;
        devInfo.queueCreateInfoCount = ld->countUniqueQueues;
        devInfo.pQueueCreateInfos = queueInfos;

    result = vkCreateDevice(ld->physDev, &devInfo, NULL, &ld->dev);

    free(queueInfos);
    
    if (result){
        fputs("Error at creating logical device\n", stderr);
        return 7;
    }
    
    vkGetDeviceQueue(ld->dev, ld->queueFamiliesId[0], 0, &ld->gfxQueue);
    vkGetDeviceQueue(ld->dev, ld->queueFamiliesId[1], 0, &ld->presQueue);
    return 0;
}

static uint32_t ansFindMemoryType(VkPhysicalDevice physDev, uint32_t typeFilter, VkMemoryPropertyFlags prop){
    VkPhysicalDeviceMemoryProperties memProps;
    vkGetPhysicalDeviceMemoryProperties(physDev, &memProps);
    for (uint32_t i = 0; i < memProps.memoryTypeCount; i++){
        if ((typeFilter & (1u << i)) && (memProps.memoryTypes[i].propertyFlags & prop) == prop)
            return i;
    }
    return UINT32_MAX;
}

static char ansMkBuffer(VkDevice dev, VkPhysicalDevice physDev, VkMemoryPropertyFlags prop, VkDeviceSize size, VkBufferUsageFlags usage,
        VkBuffer *buf, VkDeviceMemory *mem){
    VkBufferCreateInfo bufferInfo = {0};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = size;
    bufferInfo.usage = usage;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    if (vkCreateBuffer(dev, &bufferInfo, NULL, buf)) return 1;

    VkMemoryRequirements memReqs;
    vkGetBufferMemoryRequirements(dev, *buf, &memReqs);
    VkMemoryAllocateInfo allocInfo = {0};
        allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        allocInfo.allocationSize = memReqs.size;
        allocInfo.memoryTypeIndex = ansFindMemoryType(physDev, memReqs.memoryTypeBits, prop);
    if (vkAllocateMemory(dev, &allocInfo, NULL, mem)) return 2;
    if (vkBindBufferMemory(dev, *buf, *mem, 0)) return 3;
    return 0;
}

static char ansCopyBuffer(VkDevice dev, uint32_t queueFamilyId, VkQueue queue, VkBuffer src, VkBuffer dst, size_t sz){
    VkCommandPoolCreateInfo poolInfo = {VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        poolInfo.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
        poolInfo.queueFamilyIndex = queueFamilyId;
    VkCommandPool pool;
    if (vkCreateCommandPool(dev, &poolInfo, NULL, &pool)) return 1;

    VkCommandBufferAllocateInfo allocInfo = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        allocInfo.commandPool = pool;
        allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        allocInfo.commandBufferCount = 1;
    VkCommandBuffer command;
    if (vkAllocateCommandBuffers(dev, &allocInfo, &command)) return 2;

    VkCommandBufferBeginInfo commandInfo = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        commandInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    if (vkBeginCommandBuffer(command, &commandInfo)) return 3;

    VkBufferCopy region = {0};
        region.size = sz;
    vkCmdCopyBuffer(command, src, dst, 1, &region);
    if (vkEndCommandBuffer(command)) return 4;

    VkSubmitInfo submitInfo = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &command;
    if (vkQueueSubmit(queue, 1, &submitInfo, VK_NULL_HANDLE)) return 5;
    if (vkQueueWaitIdle(queue)) return 6;
    vkDestroyCommandPool(dev, pool, NULL);
    return 0;
}

int ansInitSurface(LibsData *ld){
    VkResult result;
#ifdef dontCheckFormats
    ld->surfFormat.format = VK_FORMAT_B8G8R8A8_SRGB;
    ld->surfFormat.colorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
#else
    uint32_t formatsCount;
    result = vkGetPhysicalDeviceSurfaceFormatsKHR(ld->physDev, ld->surface, &formatsCount, NULL);
    if (result){
        fputs("[Error] GetPhysicalDeviceSurfaceFormats\n", stderr);
        return 1;
    }
    VkSurfaceFormatKHR *sFormats = malloc(formatsCount * sizeof(VkSurfaceFormatKHR));
    result = vkGetPhysicalDeviceSurfaceFormatsKHR(ld->physDev, ld->surface, &formatsCount, sFormats);
    if (result|| !sFormats){
        fputs("Device dont support image format (1)\n", stderr);
        return 1;
    }
    char notfound = 1;
    for (uint32_t i = 0; i < formatsCount; i++) 
        if (sFormats[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR && sFormats[i].format == VK_FORMAT_B8G8R8A8_SRGB){
            ld->surfFormat = sFormats[i];
            notfound = 0;
            break;
        }
    free(sFormats);
    if (notfound) {
        fputs("Device dont support image format (2)\n", stderr);
        return 1;
    }
#endif
    
    result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(ld->physDev, ld->surface, &ld->surfCap);
    if (result){
        fputs("[Error] GetPhysicalDeviceSurfaceCapabilities\n", stderr);
        return 19;
    }
    return 0;
}

int ansMkSwapChain(LibsData *ld, VkPresentModeKHR vsync){
    //printf("%u\n", ld->countUniqueQueues);
    VkResult result;
    VkSwapchainCreateInfoKHR sChainInfo = {0};
        sChainInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
        sChainInfo.surface = ld->surface;
        sChainInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
        sChainInfo.clipped = VK_TRUE;
        sChainInfo.oldSwapchain = VK_NULL_HANDLE;
        sChainInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
        sChainInfo.imageArrayLayers = 1;

        sChainInfo.queueFamilyIndexCount = ld->countUniqueQueues;
        sChainInfo.pQueueFamilyIndices = ld->queueFamiliesId;
        if (ld->countUniqueQueues > 1)
            sChainInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        else
            sChainInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;

    #ifdef oldVsyncCode
        VkPresentModeKHR presMode = VK_PRESENT_MODE_FIFO_KHR; // default vsync
        uint32_t presModeCount;
        result = vkGetPhysicalDeviceSurfacePresentModesKHR(ld->physDev, surface, &presModeCount, NULL);
        if (result){
            fputs("[Error] GetPhysicalDeviceSurfacePresentModes\n", stderr);
            return 11;
        }
        VkPresentModeKHR *presModes = malloc(presModeCount * sizeof(VkPresentModeKHR));
        result = vkGetPhysicalDeviceSurfacePresentModesKHR(ld->physDev, surface, &presModeCount, presModes);
        if (result || !presModes){
            fputs("[Error] GetPhysicalDeviceSurfacePresentModes + malloc\n", stderr);
            return 11;
        }
        for (uint32_t i = 0; i < presModeCount; i++)
            if (presModes[i] == VK_PRESENT_MODE_MAILBOX_KHR) {
                presMode = VK_PRESENT_MODE_MAILBOX_KHR; // better vsync
                break; }
        sChainInfo.presentMode = presMode;
        free(presModes);
    #else
        sChainInfo.presentMode = vsync;
    #endif
    
    if (ld->surfCap.currentExtent.width != UINT32_MAX)
        sChainInfo.imageExtent = ld->surfCap.currentExtent;
    else {
        int w, h;
        glfwGetFramebufferSize(ld->win, &w, &h);
        sChainInfo.imageExtent.width  = (uint32_t)w;
        sChainInfo.imageExtent.height = (uint32_t)h;
    }
    ld->imgExtent = sChainInfo.imageExtent;
    
    if (ld->surfCap.maxImageCount == ld->surfCap.minImageCount)
        sChainInfo.minImageCount = ld->surfCap.minImageCount;
    else
        sChainInfo.minImageCount = ld->surfCap.minImageCount + 1;
    sChainInfo.preTransform = ld->surfCap.currentTransform;
    sChainInfo.imageFormat = ld->surfFormat.format;
    sChainInfo.imageColorSpace = ld->surfFormat.colorSpace;
    
    /*printf("minImageCount=%u maxImageCount=%u currentExtent=%ux%u supportedUsage=0x%x presentMode=%d format=%d colorSpace=%d\n",
    sCap.minImageCount, sCap.maxImageCount,
    sCap.currentExtent.width, sCap.currentExtent.height,
    sCap.supportedUsageFlags, sChainInfo.presentMode,
    sChainInfo.imageFormat, sChainInfo.imageColorSpace);*/
    
    result = vkCreateSwapchainKHR(ld->dev, &sChainInfo, NULL, &ld->swapchain);
    if (result){
        fputs("[Error] CreateSwapchain\n", stderr);
        return 17;
    }

    result = vkGetSwapchainImagesKHR(ld->dev, ld->swapchain, &ld->scImgc, NULL);
    if (result){
        fputs("[Error] GetSwapchainImages (1)\n", stderr);
        return 15;
    }
    //printf("%u\n", scImgc);
    VkImage *SCImgs = malloc(ld->scImgc * sizeof(VkImage));

    result = vkGetSwapchainImagesKHR(ld->dev, ld->swapchain, &ld->scImgc, SCImgs);
    if (result){
        fputs("[Error] GetSwapchainImages (2)\n", stderr);
        return 15;
    }

    ld->imgViews = malloc(ld->scImgc * sizeof(VkImageView));

    VkImageViewCreateInfo imgViewInfo = {0};
        imgViewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;    
        imgViewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        imgViewInfo.format = ld->surfFormat.format;

        imgViewInfo.components.r = VK_COMPONENT_SWIZZLE_R;
        imgViewInfo.components.g = VK_COMPONENT_SWIZZLE_G;
        imgViewInfo.components.b = VK_COMPONENT_SWIZZLE_B;
        imgViewInfo.components.a = VK_COMPONENT_SWIZZLE_A;

        imgViewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;    
        imgViewInfo.subresourceRange.baseMipLevel = 0;
        imgViewInfo.subresourceRange.layerCount = 1;
        imgViewInfo.subresourceRange.baseArrayLayer = 0;
        imgViewInfo.subresourceRange.levelCount = 1;

    for(uint32_t i = 0; i < ld->scImgc; i++){
        imgViewInfo.image = SCImgs[i];
        result = vkCreateImageView(ld->dev, &imgViewInfo, NULL, ld->imgViews+i);
        if (result){
            fputs("[Error] CreateImageView\n", stderr);
            return 21;
        }
    }
    free(SCImgs);
    return 0;
}

int ansMKDepth(LibsData *ld){
    VkFormat depthFormat = VK_FORMAT_D32_SFLOAT;
    VkExtent3D depthExtent = {ld->imgExtent.width, ld->imgExtent.height, 1};
    VkImageCreateInfo imgInfo = {0};
        imgInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        imgInfo.imageType = VK_IMAGE_TYPE_2D;
        imgInfo.extent = depthExtent;
        imgInfo.mipLevels = 1;
        imgInfo.arrayLayers = 1;
        imgInfo.format = depthFormat;
        imgInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
        imgInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        imgInfo.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
        imgInfo.samples = VK_SAMPLE_COUNT_1_BIT;
        imgInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    if (vkCreateImage(ld->dev, &imgInfo, NULL, &ld->depthImg)) return 63;

    VkMemoryRequirements req;
    vkGetImageMemoryRequirements(ld->dev, ld->depthImg, &req);
    VkMemoryAllocateInfo allocInfo = {0};
        allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        allocInfo.allocationSize = req.size;
        allocInfo.memoryTypeIndex = ansFindMemoryType(ld->physDev, req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (vkAllocateMemory(ld->dev, &allocInfo, NULL, &ld->depthMem)) return 68;
    if (vkBindImageMemory(ld->dev, ld->depthImg, ld->depthMem, 0)) return 69;

    VkImageSubresourceRange srr = {VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 1};
    VkImageViewCreateInfo viewInfo = {0};
        viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        viewInfo.image = ld->depthImg;
        viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        viewInfo.format = depthFormat;
        viewInfo.subresourceRange = srr;
    return vkCreateImageView(ld->dev, &viewInfo, NULL, &ld->depthView);
}

VkShaderModule ansCreateShader(char* filename, VkDevice dev){
    FILE *shaderFp = fopen(filename, "rb");
    if (!shaderFp) return NULL;
    fseek(shaderFp, 0, SEEK_END);
    size_t shaderFsize = (size_t)ftell(shaderFp);
    if (shaderFsize % 4){
        fclose(shaderFp); return NULL;
    }
    rewind(shaderFp);
    uint32_t *shaderFile = malloc(shaderFsize);
    fread(shaderFile, 1, shaderFsize, shaderFp);
    fclose(shaderFp);
    
    VkShaderModule shaderModule;
    VkShaderModuleCreateInfo shaderModuleInfo = {0};
        shaderModuleInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        shaderModuleInfo.codeSize = shaderFsize;
        shaderModuleInfo.pCode = shaderFile;
    VkResult result = vkCreateShaderModule(dev, &shaderModuleInfo, NULL, &shaderModule);
    free(shaderFile);
    if (result) return NULL;
    return shaderModule;
}

int ansMkRenderPassPipeline(LibsData *ld){
    VkAttachmentDescription Attachments[2] = {0}; // 0 - color, 1 - depth
        Attachments[0].format = ld->surfFormat.format;
        Attachments[0].samples = VK_SAMPLE_COUNT_1_BIT;
        Attachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        Attachments[0].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        Attachments[0].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        Attachments[0].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        Attachments[0].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        Attachments[0].finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    
        Attachments[1].format = VK_FORMAT_D32_SFLOAT;
        Attachments[1].samples = VK_SAMPLE_COUNT_1_BIT;
        Attachments[1].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        Attachments[1].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        Attachments[1].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        Attachments[1].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        Attachments[1].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        Attachments[1].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    
    VkAttachmentReference coloRef = {0};
        coloRef.attachment = 0;
        coloRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

    VkAttachmentReference depthRef = {0};
        depthRef.attachment = 1;
        depthRef.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

    VkSubpassDescription subPass = {0};
        subPass.colorAttachmentCount = 1;
        subPass.pColorAttachments = &coloRef;
        subPass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        subPass.pDepthStencilAttachment = &depthRef;

    VkSubpassDependency SPDep = {0};
        SPDep.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
        SPDep.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
        SPDep.srcSubpass = VK_SUBPASS_EXTERNAL;
        SPDep.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
        //SPDep.dstSubpass = 0;
        //SPDep.srcAccessMask = 0;

    VkRenderPassCreateInfo renderPassInfo = {0};
        renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
        renderPassInfo.attachmentCount = 2;
        renderPassInfo.pAttachments = Attachments;
        renderPassInfo.subpassCount = 1;
        renderPassInfo.pSubpasses = &subPass;
        renderPassInfo.dependencyCount = 1;
        renderPassInfo.pDependencies = &SPDep;
    
    VkResult result = vkCreateRenderPass(ld->dev, &renderPassInfo, NULL, &ld->RenderPass);

    if (result){
        fputs("[Error] CreateRenderPass\n", stderr);
        return 27;
    }
    VkShaderModule vertShader = ansCreateShader("vert.spv", ld->dev);
    if (!vertShader){
        fputs("[Error] CreateShader (vert)\n", stderr);
        return 50;
    }
    VkShaderModule fragShader = ansCreateShader("frag.spv", ld->dev);
    if (!fragShader){
        fputs("[Error] CreateShader (frag)\n", stderr);
        return 50;
    }

    VkPipelineShaderStageCreateInfo shaderStages[2] = {0}; // 0 - vert, 1 - frag
        shaderStages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        shaderStages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
        shaderStages[0].module = vertShader;
        shaderStages[0].pName = "main";
        shaderStages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        shaderStages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        shaderStages[1].module = fragShader;
        shaderStages[1].pName = "main";

    VkVertexInputBindingDescription vertBind = {0, sizeof(Vertex), VK_VERTEX_INPUT_RATE_VERTEX};
    VkVertexInputAttributeDescription vertAttr[2] = {
        {0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, pos)},
        {1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, color)}};

    VkPipelineVertexInputStateCreateInfo vertInputInfo = {VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        vertInputInfo.vertexBindingDescriptionCount = 1u;
        vertInputInfo.vertexAttributeDescriptionCount = 2u;
        vertInputInfo.pVertexBindingDescriptions = &vertBind;
        vertInputInfo.pVertexAttributeDescriptions = vertAttr;
    
    VkPipelineDepthStencilStateCreateInfo DepthStencilState = {VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
        DepthStencilState.depthTestEnable = VK_TRUE;
        DepthStencilState.depthWriteEnable = VK_TRUE;
        DepthStencilState.depthCompareOp = VK_COMPARE_OP_LESS;
        DepthStencilState.stencilTestEnable = VK_FALSE;

    VkPipelineInputAssemblyStateCreateInfo asmInputInfo = {0};
        asmInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
        asmInputInfo.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        //asmInputInfo.primitiveRestartEnable = VK_FALSE;

    VkPipelineViewportStateCreateInfo viewportInfo = {0};
        viewportInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
        viewportInfo.viewportCount = 1;
        viewportInfo.scissorCount = 1;

    VkPipelineRasterizationStateCreateInfo rasterInfo = {0};
        rasterInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
        //rasterInfo.depthClampEnable = VK_FALSE;
        //rasterInfo.rasterizerDiscardEnable = VK_FALSE;
        //rasterInfo.depthBiasEnable = VK_FALSE;
        //rasterInfo.polygonMode = VK_POLYGON_MODE_FILL;
        rasterInfo.lineWidth = 1.0f;
        rasterInfo.cullMode = VK_CULL_MODE_BACK_BIT;
        rasterInfo.frontFace = VK_FRONT_FACE_CLOCKWISE;

    VkPipelineMultisampleStateCreateInfo multiSampleInfo = {0};
        multiSampleInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
        multiSampleInfo.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        //multiSampleInfo.sampleShadingEnable = VK_FALSE;

    VkPipelineColorBlendAttachmentState colorBlendAtt = {0};
        //colorBlendAtt.blendEnable = VK_FALSE;
        colorBlendAtt.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

    VkPipelineColorBlendStateCreateInfo colorBlendInfo = {0};
        colorBlendInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
        //colorBlendInfo.logicOpEnable = VK_FALSE;
        colorBlendInfo.attachmentCount = 1;
        colorBlendInfo.pAttachments = &colorBlendAtt;

    VkDynamicState dynamicStates[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};

    VkPipelineDynamicStateCreateInfo dynamicStateInfo = {0};
        dynamicStateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
        dynamicStateInfo.dynamicStateCount = 2;
        dynamicStateInfo.pDynamicStates = dynamicStates;
    
    VkPipelineLayoutCreateInfo pipelineLayoutInfo = {VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        pipelineLayoutInfo.setLayoutCount = 1;
        pipelineLayoutInfo.pSetLayouts = &ld->descLayout;
        //pipelineLayoutInfo.pushConstantRangeCount = 0;

    result = vkCreatePipelineLayout(ld->dev, &pipelineLayoutInfo, NULL, &ld->pipelineLayout);
    if (result){
        fputs("[Error] CreatePipelineLayout\n", stderr);
        return 45;
    }

    VkGraphicsPipelineCreateInfo pipelineInfo = {0};
        pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
        pipelineInfo.stageCount = 2;
        pipelineInfo.pStages = shaderStages;
        pipelineInfo.pVertexInputState = &vertInputInfo;
        pipelineInfo.pInputAssemblyState = &asmInputInfo;
        pipelineInfo.pViewportState = &viewportInfo;
        pipelineInfo.pRasterizationState = &rasterInfo;
        pipelineInfo.pMultisampleState = &multiSampleInfo;
        pipelineInfo.pColorBlendState = &colorBlendInfo;
        pipelineInfo.pDynamicState = &dynamicStateInfo;
        pipelineInfo.layout = ld->pipelineLayout;
        pipelineInfo.renderPass = ld->RenderPass;
        pipelineInfo.pDepthStencilState = &DepthStencilState;
       //pipelineInfo.subpass = 0;
       //pipelineInfo.basePipelineHandle = VK_NULL_HANDLE;

    result = vkCreateGraphicsPipelines(ld->dev, NULL, 1, &pipelineInfo, NULL, &ld->pipeline);

    vkDestroyShaderModule(ld->dev, vertShader, NULL);
    vkDestroyShaderModule(ld->dev, fragShader, NULL);
    
    if (result){
        fputs("[Error] CreateGraphicsPipelines\n", stderr);
        return 25;
    }
    return 0;
}

int ansMkVertexBuffer(LibsData *ld){
    size_t sz = sizeof(verts);
    VkBuffer staging; VkDeviceMemory stagingMem;
    if (ansMkBuffer(ld->dev, ld->physDev, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, sz,
        VK_BUFFER_USAGE_TRANSFER_SRC_BIT, &staging, &stagingMem)){
        fputs("[Error] ansMkBuffer\n", stderr);
        return 88;
    }
    void *data;
    if (vkMapMemory(ld->dev, stagingMem, 0, sz, 0, &data)) return 71;
    memcpy(data, verts, sz);
    vkUnmapMemory(ld->dev, stagingMem);

    if (ansMkBuffer(ld->dev, ld->physDev, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, sz,
        VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, &ld->vertBuff, &ld->vertMem))
        return 72;
    if (ansCopyBuffer(ld->dev, ld->queueFamiliesId[0], ld->gfxQueue, staging, ld->vertBuff, sz))
        return 36;

    vkDestroyBuffer(ld->dev, staging, NULL);
    vkFreeMemory(ld->dev, stagingMem,NULL);
    return 0;
}

int ansMkFrameBuffers(LibsData *ld){
    ld->FrameBuffer = malloc(ld->scImgc * sizeof(VkFramebuffer));
    VkImageView FBAtt[2] = {0, ld->depthView};

    VkFramebufferCreateInfo fbInfo = {0};
        fbInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        fbInfo.renderPass = ld->RenderPass;
        fbInfo.attachmentCount = 2;
        fbInfo.width = ld->imgExtent.width;
        fbInfo.height = ld->imgExtent.height;
        fbInfo.layers = 1;
        fbInfo.pAttachments = FBAtt;
    for (uint32_t i = 0; i < ld->scImgc; i++){
        FBAtt[0] = ld->imgViews[i];
        
        VkResult result = vkCreateFramebuffer(ld->dev, &fbInfo, NULL, ld->FrameBuffer+i);
        if(result){
            fputs("[Error] CreateFramebuffer\n", stderr);
            return 3;
        }
    }
    return 0;
}

int ansMkCommand(LibsData *ld){
     VkCommandPoolCreateInfo commandPoolInfo = {0};
        commandPoolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        commandPoolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        commandPoolInfo.queueFamilyIndex = ld->queueFamiliesId[0];

    
    VkResult result = vkCreateCommandPool(ld->dev, &commandPoolInfo, NULL, &ld->CommandPool);
    if(result){
        fputs("[Error] CommandPool\n", stderr);
        return 5;
    }

    VkCommandBufferAllocateInfo CBAllocInfo = {0};
        CBAllocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        CBAllocInfo.commandBufferCount = MAX_FRAMES_IN_FLIGHT;
        CBAllocInfo.commandPool = ld->CommandPool;
        //CBAllocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;

    result = vkAllocateCommandBuffers(ld->dev, &CBAllocInfo, ld->CommandBuffers);
    if(result){
        fputs("[Error] AllocateCommandBuffers\n", stderr);
        return 4;
    }

    VkSemaphoreCreateInfo semaphoreInfo = {0};
        semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    
    VkFenceCreateInfo fenceInfo = {0};
        fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++){
        result = vkCreateSemaphore(ld->dev, &semaphoreInfo, NULL, ld->imgAvailible + i);
        if (result){
            fprintf(stderr, "[Error] CreateSemaphore (imgAvailible) (%u)\n", i);
            return 35;
        }
        result = vkCreateSemaphore(ld->dev, &semaphoreInfo, NULL, ld->renderFinished+i);
        if (result){
            fprintf(stderr, "[Error] CreateSemaphore (renderFinished) (%u)\n", i);
            return 36;
        }
        result = vkCreateFence(ld->dev, &fenceInfo, NULL, ld->fences+i);
        if (result){
            fprintf(stderr, "[Error] CreateFence (%u)\n", i);
            return 37;
        }
    }
    return 0;
}

int ansMkUniform(LibsData *ld){
    VkDeviceSize sz = sizeof(Uniform);
    for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++){
        if (ansMkBuffer (ld->dev, ld->physDev, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, sz,
            VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, ld->uniformBuf + i, ld->uniforMem + i))
            return 96;
        if (vkMapMemory(ld->dev, ld->uniforMem[i], 0, sz, 0, &ld->uniformMap[i]))
            return 95;
    }
    VkDescriptorSetLayoutBinding layoutBind = {0};
        layoutBind.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        layoutBind.descriptorCount = 1;
        layoutBind.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
    
    VkDescriptorSetLayoutCreateInfo layoutInfo = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        layoutInfo.bindingCount = 1;
        layoutInfo.pBindings = &layoutBind;
    if (vkCreateDescriptorSetLayout(ld->dev, &layoutInfo, NULL, &ld->descLayout)) return 73;

    VkDescriptorPoolSize poolSize = {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, MAX_FRAMES_IN_FLIGHT};
    VkDescriptorPoolCreateInfo descPoolInfo = {VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        descPoolInfo.maxSets = MAX_FRAMES_IN_FLIGHT;
        descPoolInfo.poolSizeCount = 1u;
        descPoolInfo.pPoolSizes = &poolSize;
    if (vkCreateDescriptorPool(ld->dev, &descPoolInfo, NULL, &ld->descPool)) return 79;

    VkDescriptorSetLayout layouts[MAX_FRAMES_IN_FLIGHT];
    for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
        layouts[i] = ld->descLayout;

    VkDescriptorSetAllocateInfo allocInfo = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        allocInfo.descriptorPool = ld->descPool;
        allocInfo.descriptorSetCount = MAX_FRAMES_IN_FLIGHT;
        allocInfo.pSetLayouts = layouts;
    if (vkAllocateDescriptorSets(ld->dev, &allocInfo, ld->descSets)) return 81;

    VkDescriptorBufferInfo descBuffInfo = {0};
        descBuffInfo.range = sz;
    VkWriteDescriptorSet write = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        write.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        write.descriptorCount = 1u;
        write.pBufferInfo = &descBuffInfo;
    for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++){
        descBuffInfo.buffer = ld->uniformBuf[i];
        write.dstSet = ld->descSets[i];
        vkUpdateDescriptorSets(ld->dev, 1, &write, 0, NULL);
    }
    return 0;
}

void ansUserActions(GLFWwindow *win, Camera* c, float v){
    //vec3 right;
    //glm_cross(c->front, c->up, right);
    //glm_normalize(right);
    if (glfwGetKey(win, GLFW_KEY_W) == GLFW_PRESS)
        glm_vec3_muladds(c->front, v, c->pos);
    if (glfwGetKey(win, GLFW_KEY_S) == GLFW_PRESS)
        glm_vec3_muladds(c->front, -v, c->pos);
    if (glfwGetKey(win, GLFW_KEY_A) == GLFW_PRESS)
        c->pos[0] -= v;
    if (glfwGetKey(win, GLFW_KEY_D) == GLFW_PRESS)
        c->pos[0] += v;
    if (glfwGetKey(win, GLFW_KEY_SPACE) == GLFW_PRESS)
        c->pos[1] -= v;
    if (glfwGetKey(win, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS)
        c->pos[1] += v;
}

int ansRunCycle(LibsData *ld){
    VkResult result; int exitCode = 0;
    uint32_t currentFrame = 0u, imgId;
    VkPipelineStageFlags waitStages[] = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};

    const size_t sz = sizeof(Uniform), off = 0ul;
    VkClearValue clearValue[2];
        clearValue[0].color = (VkClearColorValue){{0,0,0,1}};
        clearValue[1].depthStencil = (VkClearDepthStencilValue){1.0f, 0};

    Uniform u; vec3 target;
    Camera cam = {{0.0f,0.0f,3.0f}, {0.0f,0.0f,-1.0f}, {0.0f,1.0f,0.0f}};
    float aspect = (float)ld->imgExtent.width / (float)ld->imgExtent.height,
    cTime, lTime = 0.0f, deltaTime;

    VkSubmitInfo submitInfo = {0};
        submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submitInfo.commandBufferCount = 1;
        submitInfo.pWaitDstStageMask = waitStages;
        submitInfo.waitSemaphoreCount = 1;
        submitInfo.signalSemaphoreCount = 1;

    VkCommandBufferBeginInfo CBbeginInfo = {0};
        CBbeginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    
    VkRenderPassBeginInfo RPBeginInfo = {0};
        RPBeginInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        RPBeginInfo.renderPass = ld->RenderPass;
        //RPBeginInfo.renderArea.offset.x = 0;
        //RPBeginInfo.renderArea.offset.y = 0;
        RPBeginInfo.renderArea.extent = ld->imgExtent;
        RPBeginInfo.pClearValues = clearValue;
        RPBeginInfo.clearValueCount = 2;

    VkViewport viewport = {0};
        viewport.x = 0.0f;
        viewport.y = 0.0f;
        viewport.width = (float)ld->imgExtent.width;
        viewport.height = (float)ld->imgExtent.height;
        viewport.minDepth = 0.0f;
        viewport.maxDepth = 1.0f;

    VkRect2D scissor = {0};
        //scissor.offset.x = 0;
        scissor.extent = ld->imgExtent;
    
    VkPresentInfoKHR presInfo = {0};
        presInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        presInfo.swapchainCount = 1;
        presInfo.pSwapchains = &ld->swapchain;
        presInfo.waitSemaphoreCount = 1;

    while (!glfwWindowShouldClose(ld->win)) {
        //printf("frame = %u\n", currentFrame);
        glfwPollEvents();

        cTime = glfwGetTime();
        deltaTime = cTime - lTime;

        ansUserActions(ld->win, &cam, 2.5f * deltaTime);

        glm_mat4_identity(u.model);
        //glm_rotate(u.model, cTime, (vec3){0.0f, 1.0f, 0.0f});
        glm_vec3_add(cam.pos, cam.front, target);
        glm_lookat(cam.pos, target, cam.up, u.view);
        glm_perspective(0.7853981634f, aspect, 0.1f, 100.0f, u.proj);

        memcpy(ld->uniformMap[currentFrame], &u, sz);

        vkWaitForFences(ld->dev, 1, ld->fences+currentFrame, VK_TRUE, UINT64_MAX);
        vkResetFences(ld->dev, 1, ld->fences+currentFrame);

        result = vkAcquireNextImageKHR(ld->dev, ld->swapchain, UINT64_MAX, ld->imgAvailible[currentFrame], NULL, &imgId);
        if (result){
            fputs("[Error] vkAcquireNextImageKHR\n", stderr);
            exitCode = 6;
            break;
        }

        RPBeginInfo.framebuffer = ld->FrameBuffer[imgId];

        result = vkResetCommandBuffer(ld->CommandBuffers[currentFrame], 0);
        if (result){
            fputs("[Error] vkResetCommandBuffer\n", stderr);
            exitCode = 6;
            break;
        }
        result = vkBeginCommandBuffer(ld->CommandBuffers[currentFrame], &CBbeginInfo);
        if (result){
            fputs("[Error] vkBeginCommandBuffer\n", stderr);
            exitCode = 6;
            break;
        }

        vkCmdBeginRenderPass(ld->CommandBuffers[currentFrame], &RPBeginInfo, VK_SUBPASS_CONTENTS_INLINE);
        vkCmdBindPipeline(ld->CommandBuffers[currentFrame], VK_PIPELINE_BIND_POINT_GRAPHICS, ld->pipeline);

        vkCmdBindDescriptorSets(ld->CommandBuffers[currentFrame], VK_PIPELINE_BIND_POINT_GRAPHICS,
            ld->pipelineLayout, 0, 1, ld->descSets+currentFrame, 0, NULL);
        vkCmdBindVertexBuffers(ld->CommandBuffers[currentFrame], 0, 1, &ld->vertBuff, &off);

        vkCmdSetViewport(ld->CommandBuffers[currentFrame], 0, 1, &viewport);
        vkCmdSetScissor(ld->CommandBuffers[currentFrame], 0, 1, &scissor);
        vkCmdDraw(ld->CommandBuffers[currentFrame], VertCount, 1, 0, 0);

        vkCmdEndRenderPass(ld->CommandBuffers[currentFrame]);
        result = vkEndCommandBuffer(ld->CommandBuffers[currentFrame]);
        if (result){
            fputs("[Error] EndCommandBuffer\n", stderr);
            exitCode = 6;
            break;
        }
        submitInfo.pCommandBuffers = ld->CommandBuffers + currentFrame;
        submitInfo.pWaitSemaphores = ld->imgAvailible + currentFrame;
        submitInfo.pSignalSemaphores = ld->renderFinished + currentFrame;
        presInfo.pWaitSemaphores = ld->renderFinished + currentFrame;
        presInfo.pImageIndices = &imgId;

        /*result = vkQueueWaitIdle(ld->gfxQueue);
        if (result){
            fputs("[Error] QueueWaitIdle (gfx)\n", stderr);
            exitCode = 6;
            break;
        }*/
        
        result = vkQueueSubmit(ld->gfxQueue, 1, &submitInfo, ld->fences[currentFrame]);
        if (result){
            fputs("[Error] QueueSubmit\n", stderr);
            exitCode = 6;
            break;
        }

        result = vkQueueWaitIdle(ld->presQueue);
        if (result){
            fputs("[Error] QueueWaitIdle (pres)\n", stderr);
            exitCode = 6;
            break;
        }
        
        result = vkQueuePresentKHR(ld->presQueue, &presInfo);
        if (result){
            fputs("[Error] QueuePresentKHR\n", stderr);
            exitCode = 6;
            break;
        }

        currentFrame = (currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
        lTime = cTime;
    }
    return exitCode;
}

void ansClean(LibsData *ld){
    vkDeviceWaitIdle(ld->dev);

    for (uint32_t i = 0; i < ld->scImgc; i++)
        vkDestroyFramebuffer(ld->dev, ld->FrameBuffer[i], NULL);
    vkDestroyPipeline(ld->dev, ld->pipeline, NULL);
    vkDestroyPipelineLayout(ld->dev, ld->pipelineLayout, NULL);
    vkDestroyRenderPass(ld->dev, ld->RenderPass, NULL);

    for (uint32_t i = 0; i < ld->scImgc; i++)
        vkDestroyImageView(ld->dev, ld->imgViews[i], NULL);
    vkDestroySwapchainKHR(ld->dev, ld->swapchain, NULL);

    free(ld->FrameBuffer); free(ld->imgViews);

    for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
        vkDestroySemaphore(ld->dev, ld->renderFinished[i], NULL);
        vkDestroySemaphore(ld->dev, ld->imgAvailible[i], NULL);
        vkDestroyFence(ld->dev, ld->fences[i], NULL);

        vkDestroyBuffer(ld->dev, ld->uniformBuf[i], NULL);
        vkFreeMemory(ld->dev, ld->uniforMem[i], NULL);
    }
    vkDestroyBuffer(ld->dev, ld->vertBuff, NULL);
    vkFreeMemory(ld->dev, ld->vertMem, NULL);

    vkDestroyDescriptorPool(ld->dev, ld->descPool, NULL);
    vkDestroyDescriptorSetLayout(ld->dev, ld->descLayout, NULL);
    vkDestroyImageView(ld->dev, ld->depthView, NULL);
    vkDestroyImage(ld->dev, ld->depthImg, NULL);
    vkFreeMemory(ld->dev, ld->depthMem, NULL);

    vkDestroyCommandPool(ld->dev, ld->CommandPool, NULL);
    vkDestroyDevice(ld->dev, NULL);
    vkDestroySurfaceKHR(ld->instance, ld->surface, NULL);
    #ifdef DEBUG
    PFN_vkDestroyDebugUtilsMessengerEXT pfnDestroyDebugUtilsMessengerEXT =
    (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
        ld->instance, "vkDestroyDebugUtilsMessengerEXT");
    if (pfnDestroyDebugUtilsMessengerEXT)
        pfnDestroyDebugUtilsMessengerEXT(ld->instance, debugMessenger, NULL);
    #endif
    vkDestroyInstance(ld->instance, NULL);
    glfwDestroyWindow(ld->win);
    glfwTerminate();
}

AnsConfig ansGetConfig(char* filename){
    AnsConfig config = {0};
    FILE *fp = fopen(filename, "r");
    if (!fp) return config; // width = 0 -> error

    char str[CFG_MAX_STR_LEN] = {0};
    while (fgets(str, CFG_MAX_STR_LEN, fp)){
        if (str[0] == '#') continue;
        if (str[6] == 'W') // recognise strings by key symbols
            config.WinWidth = atoi(str + 14);
        else if (str[6] == 'H')
            config.WinHeight = atoi(str + 15);
        else if (str[1] == 'u'){
            if (str[18] == '0') config.VkVersion = VK_API_VERSION_1_0;
            else if (str[18] == '1') config.VkVersion = VK_API_VERSION_1_1;
            else if (str[18] == '2') config.VkVersion = VK_API_VERSION_1_2;
            else if (str[18] == '3') config.VkVersion = VK_API_VERSION_1_3;
            else config.VkVersion = VK_API_VERSION_1_4;
        }
        else if (str[0] == 'G')
            config.GpuId = atoi(str + 8);
        else {
            if (str[12] == 'f') config.Vsync = VK_PRESENT_MODE_FIFO_KHR;
            else if (str[12] == 'm') config.Vsync = VK_PRESENT_MODE_MAILBOX_KHR;
            else config.Vsync = VK_PRESENT_MODE_IMMEDIATE_KHR;
        }
    }
    if (!config.WinHeight || !config.VkVersion)
        config.WinWidth = 0;
    fclose(fp);
    return config;
}

int main(void){
    LibsData ld = {0}; LibsData* pld = &ld;
    AnsConfig ansCfg = ansGetConfig("config.cfg");
    
    //printf("%u\n", ld->countUniqueQueues);
    if (!ansCfg.WinWidth){
        fputs("[Error] Invalid or mising config file\n", stderr);
        return 6;
    }

    int exitCode = AnsMkWinInstSurf(pld, &ansCfg);
    if (exitCode) return exitCode;

    exitCode = AnsDevInit(pld, ansCfg.GpuId);
    if (exitCode) return exitCode;

    exitCode = ansInitSurface(pld);
    if (exitCode) return exitCode;
    
    exitCode = ansMkSwapChain(pld, ansCfg.Vsync);
    if (exitCode) return exitCode;

    exitCode = ansMKDepth(pld);
    if (exitCode) return exitCode;

    exitCode = ansMkUniform(pld);
    if (exitCode) return exitCode;

    exitCode = ansMkRenderPassPipeline(pld);
    if (exitCode) return exitCode;

    exitCode = ansMkVertexBuffer(pld);
    if (exitCode) return exitCode;

    exitCode = ansMkFrameBuffers(pld);
    if (exitCode) return exitCode;

    exitCode = ansMkCommand(pld);
    if (exitCode) return exitCode;

    puts("[Info] Init completed");

    exitCode = ansRunCycle(pld);

    ansClean(pld);
    return exitCode;
}
