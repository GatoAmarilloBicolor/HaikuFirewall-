#include <kernel/OS.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include <kernel/OS.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <SupportDefs.h>
#include <String.h>
#include "util.h"

// Function to get CPU count information
void get_cpu_count_info(BString& output) {
    system_info sys_info;
    get_system_info(&sys_info);
    output << sys_info.cpu_count;
}

// Function to get CPU active time information (for the first CPU)
void get_cpu_active_time_info(BString& output) {
    system_info sys_info;
    get_system_info(&sys_info);
    if (sys_info.cpu_count > 0) {
        cpu_info cpu_data;
        get_cpu_info(0, 1, &cpu_data);
        output << cpu_data.active_time << " usecs";
    } else {
        output << "N/A";
    }
}

// Function to get CPU enabled status (for the first CPU)
void get_cpu_enabled_info(BString& output) {
    system_info sys_info;
    get_system_info(&sys_info);
    if (sys_info.cpu_count > 0) {
        cpu_info cpu_data;
        get_cpu_info(0, 1, &cpu_data);
        output << (cpu_data.enabled ? "Yes" : "No");
    } else {
        output << "N/A";
    }
}

// Function to get CPU current frequency (for the first CPU)
void get_cpu_current_frequency_info(BString& output) {
    system_info sys_info;
    get_system_info(&sys_info);
    if (sys_info.cpu_count > 0) {
        cpu_info cpu_data;
        get_cpu_info(0, 1, &cpu_data);
        output.SetToFormat("%.2f GHz", (double)cpu_data.current_frequency / 1000000000.0);
    } else {
        output << "N/A";
    }
}

// Function to get system boot time information
void get_system_boot_time_info(BString& output) {
    system_info sys_info;
    get_system_info(&sys_info);
    time_t boot_time_seconds = sys_info.boot_time / 1000000LL;
    output << ctime(&boot_time_seconds);
    output.RemoveSet("\n"); // Remove the newline added by ctime
}

// Function to get kernel information
void get_kernel_info(BString& output) {
    system_info sys_info;
    get_system_info(&sys_info);
    output << "Kernel Name: " << sys_info.kernel_name << "\n";
    output << "Kernel Build Date: " << sys_info.kernel_build_date << "\n";
    output << "Kernel Build Time: " << sys_info.kernel_build_time << "\n";
    output << "Kernel Version: " << sys_info.kernel_version << "\n";
    output << "ABI: " << sys_info.abi;
}

// Function to get memory information
void get_memory_info(BString& output) {
    system_info sys_info;
    get_system_info(&sys_info);
    // Placeholder for memory info, will use util functions later
    BString temp_str;
    get_bytes_human_readable(sys_info.max_pages * B_PAGE_SIZE, temp_str);
    output << "Total RAM: " << temp_str << "\n";
    get_bytes_human_readable(sys_info.used_pages * B_PAGE_SIZE, temp_str);
    output << "Used RAM: " << temp_str << "\n";
    get_bytes_human_readable(sys_info.free_memory, temp_str);
    output << "Free Memory: " << temp_str;
}

// Function to get resource information
void get_resource_info(BString& output) {
    system_info sys_info;
    get_system_info(&sys_info);
    output << "Max Semaphores: " << sys_info.max_sems << "\n";
    output << "Used Semaphores: " << sys_info.used_sems << "\n";
    output << "Max Ports: " << sys_info.max_ports << "\n";
    output << "Used Ports: " << sys_info.used_ports << "\n";
    output << "Max Threads: " << sys_info.max_threads << "\n";
    output << "Used Threads: " << sys_info.used_threads << "\n";
    output << "Max Teams: " << sys_info.max_teams << "\n";
    output << "Used Teams: " << sys_info.used_teams;
}

// Function to get formatted CPU information (for all CPUs)
void get_cpu_info_formatted(BString& output) {
    system_info sys_info;
    get_system_info(&sys_info);

    output << "Total CPU Count: " << sys_info.cpu_count << "\n";

    cpu_info* cpu_data_array = new cpu_info[sys_info.cpu_count];

    for (int32 i = 0; i < sys_info.cpu_count; ++i) {
        get_cpu_info(i, 1, &cpu_data_array[i]);

        output << "  CPU " << i << ":\n";
        output << "    Active Time: " << cpu_data_array[i].active_time << " usecs\n";
        output << "    Enabled: " << (cpu_data_array[i].enabled ? "Yes" : "No") << "\n";
        BString freq_str;
        freq_str.SetToFormat("%.2f GHz", (double)cpu_data_array[i].current_frequency / 1000000000.0);
        output << "    Current Frequency: " << freq_str << "\n";
    }

    delete[] cpu_data_array;
}

// This main function is for CLI testing only, renamed to avoid conflict with GUI main
int cli_main() {
    BString output_str;
    get_system_boot_time_info(output_str);
    printf("Boot Time: %s\n", output_str.String());

    output_str.SetTo("");
    get_kernel_info(output_str);
    printf("Kernel Info:\n%s\n", output_str.String());

    output_str.SetTo("");
    get_memory_info(output_str);
    printf("Memory Info:\n%s\n", output_str.String());

    output_str.SetTo("");
    get_resource_info(output_str);
    printf("Resource Info:\n%s\n", output_str.String());

    output_str.SetTo("");
    get_cpu_info_formatted(output_str);
    printf("CPU Info:\n%s\n", output_str.String());

    return 0;
}

