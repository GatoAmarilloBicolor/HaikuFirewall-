#include <KernelExport.h>
#include <Drivers.h>
#include <net/if_var.h>
#include <net/net_filter.h>
#include <net/net_stack.h>
#include <sys/ioctl.h>
#include <string.h>
#include <stdio.h> // For sprintf

// Network headers for packet inspection
#include <net/if_dl.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <netinet/tcp.h>
#include <netinet/udp.h>


#include "../src/FirewallCore.h" // Include shared IOCTL definitions

#define FIREWALL_KMOD_NAME "firewall_kmod"
#define FIREWALL_DEVICE_NAME "firewall"

// Global state for the kernel module
static bool s_firewall_active = false;
static BLocker s_rules_lock("firewall_rules_lock");
static BList s_firewall_rules; // Store rules in kernel space

// --- Helper functions for kernel rules ---
static void add_kernel_rule(const firewall_rule_k* kRule) {
    s_rules_lock.Lock();
    firewall_rule_k* newRule = (firewall_rule_k*)malloc(sizeof(firewall_rule_k));
    if (newRule) {
        memcpy(newRule, kRule, sizeof(firewall_rule_k));
        s_firewall_rules.AddItem(newRule);
        dprintf(("%s: Added rule: type=%s, value=%s, allow=%d\n", FIREWALL_KMOD_NAME, newRule->type, newRule->value, newRule->allow));
    }
    s_rules_lock.Unlock();
}

static void remove_kernel_rule(const firewall_rule_k* kRule) {
    s_rules_lock.Lock();
    for (int32 i = 0; i < s_firewall_rules.CountItems(); ++i) {
        firewall_rule_k* rule = (firewall_rule_k*)s_firewall_rules.ItemAt(i);
        if (rule && strcmp(rule->type, kRule->type) == 0 && strcmp(rule->value, kRule->value) == 0) {
            s_firewall_rules.RemoveItem(i);
            free(rule);
            dprintf(("%s: Removed rule: type=%s, value=%s\n", FIREWALL_KMOD_NAME, kRule->type, kRule->value));
            break;
        }
    }
    s_rules_lock.Unlock();
}

static void clear_kernel_rules() {
    s_rules_lock.Lock();
    for (int32 i = 0; i < s_firewall_rules.CountItems(); ++i) {
        free(s_firewall_rules.ItemAt(i));
    }
    s_firewall_rules.MakeEmpty();
    dprintf(("%s: Cleared all rules.\n", FIREWALL_KMOD_NAME));
    s_rules_lock.Unlock();
}

// --- Network filter hook ---
static int firewall_filter(void* cookie, struct net_buffer* buffer) {
    if (!s_firewall_active || s_firewall_rules.IsEmpty()) {
        return B_OK; // Firewall not active or no rules, allow all traffic
    }

    // Get the IP header
    ip* ipHeader = (ip*)buffer->source; // Assuming source is the start of the IP header
    if (ipHeader == NULL) {
        return B_OK; // Not an IP packet, let it pass
    }

    // Extract packet information
    uint32 sourceIP = ntohl(ipHeader->ip_src.s_addr);
    uint8 protocol = ipHeader->ip_p;
    uint16 sourcePort = 0;
    uint16 destPort = 0;

    // Get TCP/UDP ports if applicable
    if (protocol == IPPROTO_TCP) {
        tcphdr* tcpHeader = (tcphdr*)((char*)ipHeader + (ipHeader->ip_hl << 2));
        sourcePort = ntohs(tcpHeader->th_sport);
        destPort = ntohs(tcpHeader->th_dport);
    } else if (protocol == IPPROTO_UDP) {
        udphdr* udpHeader = (udphdr*)((char*)ipHeader + (ipHeader->ip_hl << 2));
        sourcePort = ntohs(udpHeader->uh_sport);
        destPort = ntohs(udpHeader->uh_dport);
    }

    char sourceIPStr[16];
    sprintf(sourceIPStr, "%d.%d.%d.%d",
        (uint8)(sourceIP >> 24),
        (uint8)(sourceIP >> 16),
        (uint8)(sourceIP >> 8),
        (uint8)(sourceIP)
    );

    // Iterate through rules and apply logic ("first match wins")
    s_rules_lock.Lock();
    for (int32 i = 0; i < s_firewall_rules.CountItems(); ++i) {
        firewall_rule_k* rule = (firewall_rule_k*)s_firewall_rules.ItemAt(i);
        if (!rule) continue;

        bool match = false;

        if (strcmp(rule->type, "ip") == 0) {
            if (rule->startIpNum == sourceIP) {
                match = true;
            }
        } else if (strcmp(rule->type, "range") == 0) {
            if (sourceIP >= rule->startIpNum && sourceIP <= rule->endIpNum) {
                match = true;
            }
        } else if (strcmp(rule->type, "protocol") == 0) {
            if ((protocol == IPPROTO_TCP && strcasecmp(rule->value, "tcp") == 0) ||
                (protocol == IPPROTO_UDP && strcasecmp(rule->value, "udp") == 0) ||
                (protocol == IPPROTO_ICMP && strcasecmp(rule->value, "icmp") == 0)) {
                match = true;
            }
        } else if (strcmp(rule->type, "port") == 0) {
            uint16 rulePort = atoi(rule->value);
            if (protocol == IPPROTO_TCP || protocol == IPPROTO_UDP) {
                if (sourcePort == rulePort || destPort == rulePort) {
                    match = true;
                }
            }
        }

        if (match) {
            s_rules_lock.Unlock();
            if (rule->allow) {
                // dprintf(("%s: Allowing packet from %s based on rule.\n", FIREWALL_KMOD_NAME, sourceIPStr));
                return B_OK; // Allow packet
            } else {
                dprintf(("%s: Blocking packet from %s based on rule type %s value %s.\n", FIREWALL_KMOD_NAME, sourceIPStr, rule->type, rule->value));
                return B_ERROR; // Block packet
            }
        }
    }
    s_rules_lock.Unlock();

    // Default policy: If no rules match, allow the packet.
    // For a production firewall, this should likely be B_ERROR (default deny).
    return B_OK;
}

static net_filter_module_info s_firewall_filter_module = {
    { { FIREWALL_KMOD_NAME, 0, NULL }, NULL },
    firewall_filter,
    NULL // cookie
};

// --- Device driver functions ---
static status_t firewall_open(const char* name, uint32 flags, void** cookie) {
    dprintf(("%s: Device opened.\n", FIREWALL_KMOD_NAME));
    *cookie = NULL;
    return B_OK;
}

static status_t firewall_close(void* cookie) {
    dprintf(("%s: Device closed.\n", FIREWALL_KMOD_NAME));
    return B_OK;
}

static status_t firewall_free(void* cookie) {
    dprintf(("%s: Device freed.\n", FIREWALL_KMOD_NAME));
    return B_OK;
}

static status_t firewall_ioctl(void* cookie, uint32 op, void* buffer, size_t length) {
    status_t status = B_BAD_VALUE;

    switch (op) {
        case FIREWALL_ACTIVATE_MODULE:
            s_firewall_active = true;
            dprintf(("%s: Module activated.\n", FIREWALL_KMOD_NAME));
            status = B_OK;
            break;
        case FIREWALL_DEACTIVATE_MODULE:
            s_firewall_active = false;
            dprintf(("%s: Module deactivated.\n", FIREWALL_KMOD_NAME));
            status = B_OK;
            break;
        case FIREWALL_GET_MODULE_STATUS:
            if (buffer && length == sizeof(bool)) {
                *(bool*)buffer = s_firewall_active;
                dprintf(("%s: Module status requested: %d\n", FIREWALL_KMOD_NAME, s_firewall_active));
                status = B_OK;
            }
            break;
        case FIREWALL_ADD_RULE:
            if (buffer && length == sizeof(firewall_rule_k)) {
                add_kernel_rule((firewall_rule_k*)buffer);
                status = B_OK;
            }
            break;
        case FIREWALL_REMOVE_RULE:
            if (buffer && length == sizeof(firewall_rule_k)) {
                remove_kernel_rule((firewall_rule_k*)buffer);
                status = B_OK;
            }
            break;
        case FIREWALL_CLEAR_RULES:
            clear_kernel_rules();
            status = B_OK;
            break;
        default:
            dprintf(("%s: Unknown ioctl op: 0x%lx\n", FIREWALL_KMOD_NAME, op));
            status = B_BAD_VALUE;
            break;
    }

    return status;
}

static device_methods s_firewall_device_methods = {
    firewall_open,
    firewall_close,
    firewall_free,
    firewall_ioctl,
    NULL, NULL, NULL, NULL, NULL, NULL
};

static driver_module_info s_firewall_driver_module = {
    { FIREWALL_KMOD_NAME, 0, NULL },
    NULL, // firewall_std_ops
    &s_firewall_device_methods
};

// --- Module lifecycle functions ---
status_t init_hardware() {
    dprintf(("%s: init_hardware\n", FIREWALL_KMOD_NAME));
    return B_OK;
}

status_t init_driver() {
    dprintf(("%s: init_driver\n", FIREWALL_KMOD_NAME));

    // Register the network filter
    status_t status = register_net_filter(&s_firewall_filter_module);
    if (status != B_OK) {
        dprintf(("%s: Failed to register net filter: %s\n", FIREWALL_KMOD_NAME, strerror(status)));
        return status;
    }

    // Publish the device
    status = publish_device(FIREWALL_DEVICE_NAME, &s_firewall_driver_module);
    if (status != B_OK) {
        dprintf(("%s: Failed to publish device %s: %s\n", FIREWALL_KMOD_NAME, FIREWALL_DEVICE_NAME, strerror(status)));
        unregister_net_filter(&s_firewall_filter_module);
        return status;
    }

    dprintf(("%s: Device %s published.\n", FIREWALL_KMOD_NAME, FIREWALL_DEVICE_NAME));
    return B_OK;
}

void uninit_driver() {
    dprintf(("%s: uninit_driver\n", FIREWALL_KMOD_NAME));
    unregister_net_filter(&s_firewall_filter_module);
    clear_kernel_rules(); // Clean up allocated memory
    dprintf(("%s: Net filter unregistered.\n", FIREWALL_KMOD_NAME));
}

const char** publish_names() {
    static const char* names[] = { FIREWALL_DEVICE_NAME, NULL };
    return names;
}
