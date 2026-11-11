// Windows address arena for the offline lifter and isolated original-kernel trial.
// This supplies real committed guest pages; it is not a Win32 game runtime,
// signal handler or write-watch implementation. Kernel integration is validated separately.
#include "runtime/guest_memory.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace recomp {
bool GuestMemory::Reserve(unsigned bits) {
  if (base_ || bits < 12 || bits > 36) return false;
  SYSTEM_INFO info{}; GetSystemInfo(&info); host_page_ = info.dwPageSize;
  if (host_page_ != kPageSize) return false;
  size_ = uint64_t(1) << bits;
  base_ = static_cast<uint8_t*>(VirtualAlloc(nullptr, size_ * (bits > 32 ? 2 : 1), MEM_RESERVE, PAGE_NOACCESS));
  if (!base_) { size_ = 0; return false; }
  pages_.assign(size_ / kPageSize, 0); return true;
}
void GuestMemory::HostRange(gaddr va, uint64_t size, uint64_t* start, uint64_t* end) const {
  *start = va & ~(uint64_t(kPageSize) - 1);
  *end = (va + size + kPageSize - 1) & ~(uint64_t(kPageSize) - 1);
}
bool GuestMemory::HostPageInUse(uint64_t off) const { return IsCommitted(off); }
bool GuestMemory::Commit(gaddr va, uint64_t size, Prot prot) {
  if (!size) return true;
  if (!InRange(va, size)) return false;
  uint64_t first, end; HostRange(va, size, &first, &end);
  if (!VirtualAlloc(base_ + first, end - first, MEM_COMMIT, PAGE_READWRITE)) return false;
  for (auto at = first; at < end; at += kPageSize) pages_[at / kPageSize] = kCommitted | uint8_t(prot);
  return true;
}
bool GuestMemory::Protect(gaddr va, uint64_t size, Prot prot) {
  if (!size) return true;
  if (!InRange(va, size)) return false;
  uint64_t first, end; HostRange(va, size, &first, &end);
  for (auto at = first; at < end; at += kPageSize) if (!IsCommitted(at)) return false;
  // Like SwARc's arena, host pages stay RW; guest protection is metadata.
  for (auto at = first; at < end; at += kPageSize) pages_[at / kPageSize] = kCommitted | uint8_t(prot);
  return true;
}
void GuestMemory::Decommit(gaddr va, uint64_t size, bool) {
  if (!size || !InRange(va, size)) return;
  uint64_t first, end; HostRange(va, size, &first, &end);
  if (VirtualFree(base_ + first, end - first, MEM_DECOMMIT))
    for (auto at = first; at < end; at += kPageSize) pages_[at / kPageSize] = 0;
}
bool GuestMemory::IsCommitted(gaddr va) const { return va < size_ && (pages_[va / kPageSize] & kCommitted); }
Prot GuestMemory::QueryProt(gaddr va) const { return IsCommitted(va) ? Prot(pages_[va / kPageSize] & ~kCommitted) : Prot::None; }
}
