#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion::Vulkan
{
    class FVulkanRenderBackend;
    struct FTexture;

    // - Descriptor Pool -

    struct FUSIONVULKANRENDERER_API FDescriptorPool
    {
        static constexpr u32 kMaxSetsPerPool = 128;
        // The most descriptors of one type in any set layout. Raise it if a layout needs more.
        static constexpr u32 kMaxDescriptorsPerSet = 3;

        FDescriptorPool(FVulkanRenderBackend* renderBackend, VkDevice device) 
    		: m_RenderBackend(renderBackend), m_Device(device)
        {
            Grow();
        }

        ~FDescriptorPool();

        void Grow();

        void Reset();

        VkDescriptorSet Allocate(VkDescriptorSetLayout setLayout);

        FVulkanRenderBackend* m_RenderBackend = nullptr;
        VkDevice m_Device = VK_NULL_HANDLE;
        
        int m_CurPoolIndex = 0;
        u32 m_SetsInCurPool = 0;
        TArray<VkDescriptorPool> m_Pools{};
    };

    // - Shader -

    struct FUSIONVULKANRENDERER_API FGraphicsPipeline : FIntrusiveBase
    {
    public:

        FGraphicsPipeline(VkDevice device);

        ~FGraphicsPipeline();

        
        VkDevice m_Device = VK_NULL_HANDLE;

        VkShaderModule m_VertexModule = VK_NULL_HANDLE;
        VkShaderModule m_FragmentModule = VK_NULL_HANDLE;

        TArray<VkDescriptorSetLayout> m_SetLayouts{};
        VkPipelineLayout m_PipelineLayout = VK_NULL_HANDLE;
        
        VkPipeline m_Pipeline = VK_NULL_HANDLE;

        TArray<VkSampler> m_ImmutableSamplers{};
    };

    struct FUSIONVULKANRENDERER_API FSwapChain : FIntrusiveBase
    {
    public:

        FSwapChain(FVulkanRenderBackend* renderBackend, VkDevice device);

        ~FSwapChain();

        // False while the window has no pixels (ex: minimized on Windows). It must not be acquired, drawn or presented.
        bool IsDrawable() const { return m_Width > 0 && m_Height > 0; }

        FVulkanRenderBackend* m_RenderBackend = nullptr;
        VkInstance m_Instance = VK_NULL_HANDLE;
        VkDevice m_Device = VK_NULL_HANDLE;

        FWindowHandle m_Window = FWindowHandle::NullValue;
        VkSurfaceKHR m_Surface = VK_NULL_HANDLE;
        VkSwapchainKHR m_SwapChain = VK_NULL_HANDLE;

        TArray<IPtr<FTexture>> m_Images{};
        TArray<VkFramebuffer> m_FrameBuffers{};

        u32 m_Width = 0, m_Height = 0;

        // Indexed by frame-in-flight slot.
        TArray<VkSemaphore> m_ImageAcquiredSemaphores{};

        // Signaled by the frame's submit and waited on by vkQueuePresentKHR.
        TArray<VkSemaphore> m_RenderFinishedSemaphores{};

        uint32_t m_CurrentImageIndex = UINT32_MAX;
    };

    struct FRenderTarget : FIntrusiveBase
    {
        FInstanceHandle Instance;

        ERenderTargetType Type = ERenderTargetType::Window;

        FWindowHandle Window{};

        IPtr<FRenderSnapshot> Snapshot = nullptr;
    };

    // - Render Instance -

    struct FUSIONVULKANRENDERER_API FRenderInstance : FIntrusiveBase
    {
        // Per ApplicationInstance data goes here

        FAtlasHandle FontAtlas;
        FAtlasHandle ImageAtlas;

        VkDescriptorSet GlobalSet = VK_NULL_HANDLE;
    };

    // - Render Backend -

    struct FDeferredDestruction
    {
        int m_FrameCounter = 2;

        FDelegate<void()> m_Destruction{};
    };
    
    class FUSIONVULKANRENDERER_API FVulkanRenderBackend : public IFRenderBackend
    {
    public:

        static constexpr u32 kImageCount = 2;
        static constexpr VkDeviceSize kVertexBufferOffsetAlignment = 4;
        static constexpr VkDeviceSize kIndexBufferOffsetAlignment = 4;

        static constexpr VkDeviceSize kBufferInitialSize = 1_MB;
        static constexpr VkDeviceSize kBufferGrowSize = 4_MB;

        static constexpr VkDeviceSize kStagingBufferInitialSize = 1_MB;
        static constexpr VkDeviceSize kStagingBufferGrowSize = 4_MB;

        static constexpr SizeT kUploadArenaGrowSize = 1_MB;

        // Set and binding numbers. Must match Core.slang.
        static constexpr int kGlobalSetIndex = 0;
        static constexpr int kViewDataSetIndex = 1;
        static constexpr int kLayerDataSetIndex = 2;
        static constexpr int kDrawDataSetIndex = 3;

        static constexpr u32 kImageAtlasBinding = 1;
        static constexpr u32 kFontAtlasBinding = 2;
        static constexpr u32 kSamplerBinding = 3;

        FVulkanRenderBackend(IFPlatformBackend* platformBackend) : IFRenderBackend(platformBackend)
        {
	        
        }

        VkInstance GetVkInstance()
        {
            return m_VulkanInstance;
        }

        VkDevice GetVkDevice()
        {
            return m_Device;
        }

        VmaAllocator GetVmaAllocator()
        {
            return m_Allocator;
        }

        bool IsUnifiedMemory() const
        {
            return m_IsUnifiedMemory;
        }

        bool IsResizableBAR() const
        {
            return m_IsResizableBAR;
        }

        VkQueue GetGraphicsQueue() const
        {
            return m_GraphicsQueue;
        }

        const VkPhysicalDeviceFeatures& GetFeatures() const
        {
            return m_PhysicalDeviceFeatures;
        }

        EGraphicsBackendType GetGraphicsBackendType() override
        {
            return EGraphicsBackendType::Vulkan;
        }

        FRenderBackendCapabilities GetRenderCapabilities() override;

        bool IsInitialized(FInstanceHandle instance) override
        {
            return m_Instances.Contains(instance);
        }

        bool InitializeInstance(FInstanceHandle instance) override;

        void ShutdownInstance(FInstanceHandle instance) override;

        bool RenderTick() override;

        void SubmitSnapshot(FRenderTargetHandle renderTarget, IntrusivePtr<FRenderSnapshot> snapshot) override;

        template<typename TFunc>
        void DeferDestruction(TFunc&& functor)
        {
            m_DeferredDestruction.Add({
                .m_FrameCounter = kImageCount,
                .m_Destruction = functor
            });
        }

        // - Atlas -

        FAtlasHandle CreateLayeredAtlas(bool grayscale, u32 resolution, u32 numLayers) override;

        void UploadAtlasRegionAsync(FAtlasHandle atlas, u32 layer,
            FVec2i pos, FVec2i size,
            const u8* pixels, int pitch) override;

        void GrowLayeredAtlas(FAtlasHandle atlas, u32 numLayers) override;

        void SetFontAtlas(FInstanceHandle instance, FAtlasHandle atlas) override;

        void SetImageAtlas(FInstanceHandle instance, FAtlasHandle atlas) override;

        void DestroyAtlas(FAtlasHandle atlas) override;

        // - Render Target -

        FRenderTargetHandle AcquireWindowRenderTarget(FInstanceHandle instance, FWindowHandle window) override;

        void ReleaseRenderTarget(FInstanceHandle instance, FRenderTargetHandle renderTarget) override;

	private:

        void TickDestructionQueue();

		// - Vulkan Lifecycle -

		void InitializeVulkan();

		void ShutdownVulkan();

        // - Main Pipeline -

        //! @brief Creates the pipeline that draws the whole UI with Fusion.slang.
        void CreateMainPipeline();

        VkShaderModule CreateShaderModule(const FShaderModule& shader);

        VkSampler CreateMainSampler();

        //! @brief The bindings don't need a count or stage flags: all get a count of 1 and these stages.
        VkDescriptorSetLayout CreateSetLayout(VkShaderStageFlags stages, TArray<VkDescriptorSetLayoutBinding> bindings);

        // - Draw Data -

        //! @brief Copies all snapshots to the GPU and creates the descriptor sets that let the shader read them.
        void UploadDrawData();

        //! @brief Points a set's bindings 0, 1, 2... at these parts of the draw buffer.
        void WriteBufferSet(VkDescriptorSet set, VkDescriptorType type, std::initializer_list<FBufferView> buffers);

        void TransitionImageLayout(VkCommandBuffer cmdBuffer, VkImage image, VkImageLayout curLayout, VkImageLayout toLayout, VkImageSubresourceRange subresourceRange);

        void TransitionAtlasImageLayout(VkCommandBuffer cmdBuffer, FTextureAtlas* atlas, VkImageLayout toLayout);

        void TransferWriteBarrier(VkCommandBuffer cmdBuffer);

        // - Window & SwapChain -

        void UpdateAllSwapChains();

        void CreateOrUpdateSwapChain(FWindowHandle window);

        void DestroySwapChain(FWindowHandle window);

        void OnWindowCreated(FWindowHandle window) override;

        void OnWindowDestroyed(FWindowHandle window) override;

        void OnWindowResized(FWindowHandle window, u32 newWidth, u32 newHeight) override;

        void OnWindowMaximized(FWindowHandle window) override;

        void OnWindowMinimized(FWindowHandle window) override;

        void OnWindowRestored(FWindowHandle window) override;
        void OnWindowShown(FWindowHandle window) override;
        void OnWindowExposed(FWindowHandle window) override;

    private:

        using FArena = TStableGrowthArray<u8, kUploadArenaGrowSize>;
        using FBufferImageCopyArray = TStableGrowthArray<VkBufferImageCopy, 128>;

        THashMap<FInstanceHandle, IntrusivePtr<FRenderInstance>> m_Instances;

        // - States -

        bool m_NeedsRender = true;

        // - Vulkan Data -
		
		VkInstance m_VulkanInstance = VK_NULL_HANDLE;
        VkDebugUtilsMessengerEXT m_VkMessenger = VK_NULL_HANDLE;

		// - Physical Device -

		VkPhysicalDevice m_PhysicalDevice = VK_NULL_HANDLE;
		VkPhysicalDeviceProperties m_PhysicalDeviceProperties{};
        VkPhysicalDeviceFeatures m_PhysicalDeviceFeatures{};
		VkPhysicalDeviceMemoryProperties m_PhysicalDeviceMemoryProperties{};

        TArray<VkQueueFamilyProperties> m_QueueFamilyProperties;

        // - Memory Capabilities -

		bool m_IsUnifiedMemory = false;
        bool m_IsResizableBAR = false;

        // - Surface -

        VkSurfaceCapabilitiesKHR m_SurfaceCapabilities{};   // TestSurface properties: image size, extent, etc
        TArray<VkSurfaceFormatKHR> m_SurfaceFormats;  // TestSurface image supported formats
        TArray<VkPresentModeKHR> m_PresentationModes; // How images should be presented to the screen
        VkFormat m_SwapChainFormat = VK_FORMAT_UNDEFINED;

        // - Device -

		VkDevice m_Device = VK_NULL_HANDLE;

        // - Queues -
        
        int m_QueueFamilyIndex = -1;
        uint32_t m_QueueCount = 0;
        VkQueue m_GraphicsQueue = VK_NULL_HANDLE;
        VkQueue m_PresentQueue = VK_NULL_HANDLE;

        // - VMA Allocator -

        VmaAllocator m_Allocator = VK_NULL_HANDLE;

        // - Command Pools & Buffers -

        VkCommandPool m_CommandPool = VK_NULL_HANDLE;

        // - SwapChain -

        THashMap<FWindowHandle, IPtr<FSwapChain>> m_SwapChainsByWindowHandle;

        // - Render Targets -

        FRenderTargetHandle::IndexType m_RenderTargetIndexAllocator = 0;
        THashMap<FRenderTargetHandle, IPtr<FRenderTarget>> m_RenderTargetsByHandle;

        // - Render Passes -

        VkRenderPass m_RenderPass = VK_NULL_HANDLE;
        VkRenderPass m_MipMapRenderPass = VK_NULL_HANDLE;

        // - Pipelines -

        IPtr<FGraphicsPipeline> m_MainPipeline;
        IPtr<FGraphicsPipeline> m_MipMapPipeline;

        // - Per Frame Rendering Resources -

        u32 m_FrameSlot = 0;
        
        TArray<FDescriptorPool*, kImageCount> m_PoolsPerFrame;
        TStaticArray<IPtr<FMappedBuffer>, kImageCount> m_UIDrawDataBuffers;

        TArray<VkCommandBuffer, kImageCount> m_CommandBuffers;
        TArray<VkFence, kImageCount> m_RenderFinishedFences;

        TArray<FDeferredDestruction> m_DeferredDestruction;

        // - Transient Resources -

        TArray<FDrawDataBufferViews> m_OffsetDataPerSnapshot;
        TStaticArray<IPtr<FMappedBuffer>, kImageCount> m_StagingBuffers;

        FBufferImageCopyArray m_BufferImageCopies;

        // - Upload Arena -

        FArena m_UploadArena;

        // - Null Buffer -

        FBuffer* m_NullBuffer = nullptr;
        VkDescriptorBufferInfo m_NullBufferInfo{};

        // - Atlas Resources -

        struct FAtlasUploadRegion
        {
            FAtlasHandle Handle;
            u32 Layer = 0;
            FVec2i Pos, Size;
            SizeT DataOffset = 0;
            SizeT DataSize = 0;

            // Upload Data
            SizeT MappedDataOffset = 0;
        };

        FAtlasHandle::IndexType m_AtlasIndexAllocator = 0;
        THashMap<FAtlasHandle, IPtr<FTextureAtlas>> m_AtlasesByHandle;
        THashMap<FAtlasHandle, TArray<FAtlasUploadRegion>> m_PendingAtlasUploads;
    };

} // namespace Fusion
