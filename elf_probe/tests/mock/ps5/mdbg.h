#pragma once
#include <stdint.h>
#include <sys/types.h>
#include <stddef.h>
/* Test declaration matching SDK v0.43 public interface. Never deployed. */
int mdbg_copyout(pid_t pid,intptr_t addr,void *buf,size_t len);
int mdbg_copyin(pid_t pid,const void *buf,intptr_t addr,size_t len);
