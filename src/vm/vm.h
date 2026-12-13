#pragma once

#include <stddef.h>
#include <stdint.h>

#include "abi/application.h"

constexpr size_t POCKETOS_VM_MEMORY_BYTES = 512;
constexpr size_t POCKETOS_VM_CODE_BYTES = 768;
constexpr uint32_t POCKETOS_VM_DEFAULT_BUDGET = 256;

enum class PocketOSVmStatus : uint8_t {
    Empty, Ready, Running, Halted, InvalidPackage, InvalidInstruction,
    MemoryBounds, BudgetExceeded, HostFailure
};

enum class PocketOSVmLifecycle : uint8_t { Init = 0, Update = 1, Event = 2, Exit = 3 };

struct PocketOSVm {
    const uint8_t* code = nullptr;
    size_t code_size = 0;
    size_t entry[4] = {};
    uint8_t memory[POCKETOS_VM_MEMORY_BYTES] = {};
    size_t memory_size = 0;
    uint32_t budget = POCKETOS_VM_DEFAULT_BUDGET;
    PocketOSVmStatus status = PocketOSVmStatus::Empty;
};

bool pocket_os_vm_load(PocketOSVm& vm,const void* package,size_t size);
bool pocket_os_vm_validate(PocketOSVm& vm);
bool pocket_os_vm_instantiate(PocketOSVm& vm);
PocketOSVmStatus pocket_os_vm_run(PocketOSVm& vm,PocketOSApplicationAbi& host,
                                  PocketOSVmLifecycle lifecycle,
                                  const PocketOSAbiEvent* event=nullptr);
