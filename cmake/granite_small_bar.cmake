# Granite (third_party/parallel-gs/Granite) with buffers kept out of a small host-visible window (Lux Antiqua). Without
# Resizable BAR the memory both the CPU and the GPU reach (BufferDomain::LinkedDeviceHost*) is a heap of 256 MiB
# shared with every program. Once it is over its budget, each allocation there collects, logs, fails and only then
# falls back: seen on 2026-12-03 as a game at a few pictures a second. With a heap that small the fallback's domain is
# taken from the start (the system's memory, or the GPU's own for the PreferDevice buffers, which are all made with
# their data). KF4_SMALL_BAR=keep: Granite's own way, to compare. Made in Granite's checkout at configure, as the other
# granite_*.cmake. Run after kf4_granite_dynamic_state (it defines kf4_granite_replace).

function(kf4_granite_small_bar granite)
    kf4_granite_replace(${granite}/vulkan/device.cpp
        "\tAllocationMode mode;\n\tif ((create_info.misc & BUFFER_MISC_EXTERNAL_MEMORY_BIT) != 0)\n"
        "\t// (lux-antiqua) a host-visible window of 256 MiB at most is left alone (cmake/granite_small_bar.cmake)\n\tif ((create_info.domain == BufferDomain::LinkedDeviceHost ||\n\t     create_info.domain == BufferDomain::LinkedDeviceHostPreferDevice) &&\n\t    (create_info.misc & BUFFER_MISC_EXTERNAL_MEMORY_BIT) == 0)\n\t{\n\t\tauto &type = mem_props.memoryTypes[memory_type];\n\t\tconst VkMemoryPropertyFlags window = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT | VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT;\n\t\tconst char *keep = getenv(\"KF4_SMALL_BAR\");\n\t\tif ((type.propertyFlags & window) == window &&\n\t\t    mem_props.memoryHeaps[type.heapIndex].size <= VkDeviceSize(256) * 1024 * 1024 &&\n\t\t    !(keep && strcmp(keep, \"keep\") == 0))\n\t\t{\n\t\t\tuint32_t other = find_memory_type(create_info.domain == BufferDomain::LinkedDeviceHost ?\n\t\t\t                                  BufferDomain::Host : BufferDomain::Device,\n\t\t\t                                  reqs.memoryRequirements.memoryTypeBits);\n\t\t\tif (other != UINT32_MAX)\n\t\t\t\tmemory_type = other;\n\t\t}\n\t}\n\n\tAllocationMode mode;\n\tif ((create_info.misc & BUFFER_MISC_EXTERNAL_MEMORY_BIT) != 0)\n")
endfunction()
