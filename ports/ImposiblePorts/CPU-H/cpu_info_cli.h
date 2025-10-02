#ifndef CPU_INFO_CLI_H
#define CPU_INFO_CLI_H

#include <SupportDefs.h>
#include <String.h>
#include "util.h"

// Function declarations from cpu_info_cli.cpp
void get_cpu_count_info(BString& output);
void get_cpu_active_time_info(BString& output);
void get_cpu_enabled_info(BString& output);
void get_cpu_current_frequency_info(BString& output);
void get_system_boot_time_info(BString& output);
void get_kernel_info(BString& output);
void get_memory_info(BString& output);
void get_resource_info(BString& output);
void get_cpu_info_formatted(BString& output);

#endif // CPU_INFO_CLI_H
