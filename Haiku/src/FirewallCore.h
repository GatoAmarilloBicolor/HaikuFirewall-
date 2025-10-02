#ifndef FIREWALL_CORE_H
#define FIREWALL_CORE_H

#include <string>
#include <vector>
#include <iostream>
#include <SupportDefs.h>
#include <Drivers.h> // For _IOC
#include <sys/ioctl.h> // For _IOC
#include <sys/ioccom.h> // For _IOC macro
#include <errno.h> // For strerror(errno)

// Structure for passing rules to the kernel module
struct firewall_rule_k {
    char type[16]; // "ip", "range", "protocol", "port"
    char value[64]; // IP, startIp, protocol, port
    char endValue[64]; // For ranges (endIp)
    uint32 startIpNum; // Numeric representation for IP ranges
    uint32 endIpNum;   // Numeric representation for IP ranges
    bool allow;
};

// IOCTL commands for kernel module communication
#define FIREWALL_IOCTL_BASE 'FWR'

enum {
    FIREWALL_ACTIVATE_MODULE = _IOC(FIREWALL_IOCTL_BASE, 1, 0),
    FIREWALL_DEACTIVATE_MODULE = _IOC(FIREWALL_IOCTL_BASE, 2, 0),
    FIREWALL_GET_MODULE_STATUS = _IOC(FIREWALL_IOCTL_BASE, 3, 0),
    FIREWALL_ADD_RULE = _IOC(FIREWALL_IOCTL_BASE, 4, sizeof(firewall_rule_k)),
    FIREWALL_REMOVE_RULE = _IOC(FIREWALL_IOCTL_BASE, 5, sizeof(firewall_rule_k)),
    FIREWALL_CLEAR_RULES = _IOC(FIREWALL_IOCTL_BASE, 6, 0),
    // Add more commands for rule management later
};

struct FirewallRule {
    std::string type; // "ip", "range", "protocol", "port"
    std::string value; // IP, startIp, protocol, port
    std::string endValue; // For ranges (endIp)
    uint32 startIpNum; // Numeric representation for IP ranges
    uint32 endIpNum;   // Numeric representation for IP ranges
    bool allow;
};

class FirewallCore {
public:
    FirewallCore();

    bool IsPacketAllowed(const std::string& ipAddress, const std::string& protocol, const std::string& port) const;
    void AddFirewallRule(const std::string& ipAddress, bool allow);
    void RemoveFirewallRule(const std::string& ipAddress);
    void ClearFirewallRules();
    const std::vector<FirewallRule>& GetFirewallRules() const;
    size_t CountFirewallRules() const;
    void SearchFirewallRule(const std::string& ipAddress) const;
    void BlockAllTraffic();
    void AllowAllTraffic();
    void BlockTrafficFromRange(const std::string& startIp, const std::string& endIp);
    void AllowTrafficFromRange(const std::string& startIp, const std::string& endIp);
    void BlockTrafficByProtocol(const std::string& protocol);
    void AllowTrafficByProtocol(const std::string& protocol);
    void BlockTrafficByPort(const std::string& port);
    void AllowTrafficByPort(const std::string& port);

    // New methods for rule persistence
    void SaveRules();
    void LoadRules();

    void ActivateModule();
    void DeactivateModule();
    bool IsModuleActive() const;

public:
    bool _IsValidIp(const std::string& ipAddress) const;

private:
    std::vector<FirewallRule> fFirewallRules;
    bool fIsModuleActive;
    std::string GetRulesFilePath() const;
    uint32 _IpToUInt(const std::string& ipAddress) const;
};

#endif // FIREWALL_CORE_H
