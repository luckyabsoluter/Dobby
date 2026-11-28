
#include "dobby_internal.h"
#include "core/arch/Cpu.h"

#include <unistd.h>
#include <sys/mman.h>
#include <string.h>
#include <stdlib.h>

#if !defined(__APPLE__)
PUBLIC MemoryOperationError DobbyCodePatch(void *address, uint8_t *buffer, uint32_t buffer_size) {
#if defined(__ANDROID__) || defined(__linux__)
  if (!address || !buffer || buffer_size == 0)
    return kMemoryOperationError;
  int page_size = (int)sysconf(_SC_PAGESIZE);
  if (page_size <= 0 || (uintptr_t)address + buffer_size < (uintptr_t)address)
    return kMemoryOperationError;
  uintptr_t patch_page = ALIGN_FLOOR(address, page_size);
  uintptr_t patch_end_page = ALIGN_FLOOR((uintptr_t)address + buffer_size - 1, page_size);
  size_t patch_size = patch_end_page - patch_page + page_size;

  auto original = static_cast<uint8_t *>(malloc(buffer_size));
  if (!original)
    return kMemoryOperationError;

  // change page permission as rwx
  if (mprotect((void *)patch_page, patch_size, PROT_READ | PROT_WRITE | PROT_EXEC) != 0) {
    free(original);
    return kMemoryOperationError;
  }

  // patch buffer
  memcpy(original, address, buffer_size);
  memcpy(address, buffer, buffer_size);

  addr_t clear_start_ = (addr_t)address;
  ClearCache((void *)clear_start_, (void *)(clear_start_ + buffer_size));

  // restore page permission
  if (mprotect((void *)patch_page, patch_size, PROT_READ | PROT_EXEC) != 0) {
    memcpy(address, original, buffer_size);
    ClearCache((void *)clear_start_, (void *)(clear_start_ + buffer_size));
    if (mprotect((void *)patch_page, patch_size, PROT_READ | PROT_EXEC) != 0)
      ERROR_LOG("[code patch] failed to restore page permissions after rollback");
    free(original);
    return kMemoryOperationError;
  }
  free(original);
#endif
  return kMemoryOperationSuccess;
}

#endif
