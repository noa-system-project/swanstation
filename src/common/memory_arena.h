#pragma once
#include "types.h"
#include <limits>
#include <optional>

// NOA System (noa-system-project/RetroPiFreak#929): iOS / iPadOS apps run in a sandbox that refuses POSIX shared
// memory (shm_open fails with EPERM). There the arena is one anonymous private mapping, and a view is a pointer into it.
// Only the plain RAM view is supported (no fastmem mirrors or fixed addresses, which are used by the recompiler only).
#if defined(__APPLE__)
#include <TargetConditionals.h>
#if TARGET_OS_IPHONE
#define MEMORY_ARENA_ANONYMOUS 1
#endif
#endif

namespace Common {
class MemoryArena
{
public:
  class View
  {
  public:
    static constexpr size_t RESERVED_REGION_OFFSET = std::numeric_limits<size_t>::max();

    View(MemoryArena* parent, void* base_pointer, size_t arena_offset, size_t mapping_size, bool writable);
    View(View&& view);
    ~View();

    void* GetBasePointer() const { return m_base_pointer; }
    size_t GetMappingSize() const { return m_mapping_size; }

  private:
    MemoryArena* m_parent;
    void* m_base_pointer;
    size_t m_arena_offset;
    size_t m_mapping_size;
    bool m_writable;
  };

  MemoryArena();
  ~MemoryArena();

  static void* FindBaseAddressForMapping(size_t size);

  ALWAYS_INLINE size_t GetSize() const { return m_size; }

  bool IsValid() const;
  bool Create(size_t size, bool writable, bool executable);
  void Destroy();

  std::optional<View> CreateView(size_t offset, size_t size, bool writable, bool executable,
                                 void* fixed_address = nullptr);

  std::optional<View> CreateReservedView(size_t size,  void* fixed_address = nullptr);

  void* CreateViewPtr(size_t offset, size_t size, bool writable, bool executable, void* fixed_address = nullptr);
  bool FlushViewPtr(void* address, size_t size);
  bool ReleaseViewPtr(void* address, size_t size);

  void* CreateReservedPtr(size_t size, void* fixed_address = nullptr);
  bool ReleaseReservedPtr(void* address, size_t size);

  static bool SetPageProtection(void* address, size_t length, bool readable, bool writable, bool executable);

private:
#if defined(MEMORY_ARENA_ANONYMOUS)
  void* m_anonymous_base = nullptr;
#endif
#if defined(_WIN32)
  void* m_file_handle = nullptr;
#elif defined(__linux__) || defined(ANDROID) || defined(__APPLE__) || defined(__FreeBSD__)
  int m_shmem_fd = -1;
#endif

  size_t m_size = 0;
  bool m_writable = false;
  bool m_executable = false;
};
} // namespace Common
