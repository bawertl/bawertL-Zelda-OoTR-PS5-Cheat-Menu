#pragma once
#include <sys/types.h>
#include <sys/time.h>
struct kinfo_proc {int ki_structsize; pid_t ki_pid,ki_ppid; struct timeval ki_start; char ki_comm[20];};
#include <stdint.h>
struct kinfo_vmentry {int kve_structsize,kve_type; uint64_t kve_start,kve_end,kve_offset,kve_vn_fileid; uint32_t kve_vn_fsid; int kve_flags,kve_resident,kve_private_resident,kve_protection; char kve_path[1024];};
