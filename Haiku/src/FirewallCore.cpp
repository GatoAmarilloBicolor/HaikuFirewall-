#include "FirewallCore.h"
#include "FirewallLogger.h"
#include <fstream>
#include <Path.h>
#include <FindDirectory.h>
#include <support/String.h>
#include <regex>
#include <sstream>
#include <fcntl.h> // For open, close
#include <sys/ioctl.h> // For ioctl

#define FIREWALL_DEVICE_PATH "/dev/firewall" // Device path for kernel module

std::string FirewallCore::GetRulesFilePath() const {
    BPath path;
    find_directory(B_USER_SETTINGS_DIRECTORY, &path);
    path.Append("firewall_rules.conf");
    return BString(path.Path()).String();
}

uint32 FirewallCore::_IpToUInt(const std::string& ipAddress) const {
    uint32 ipNum = 0;
    std::stringstream ss(ipAddress);
    std::string segment;
    for (int i = 0; i < 4; ++i) {
        std::getline(ss, segment, '.');
        ipNum = (ipNum << 8) | std::stoul(segment);
    }
    return ipNum;
}

bool FirewallCore::_IsValidIp(const std::string& ipAddress) const {
    const std::regex ipRegex(R"(^((25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.){3}(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)$)");
    return std::regex_match(ipAddress, ipRegex);
}

FirewallCore::FirewallCore()
    : fIsModuleActive(false) {
    LoadRules();
}

void FirewallCore::ActivateModule() {
    int fd = open(FIREWALL_DEVICE_PATH, O_RDWR);
    if (fd < 0) {
        BString msg;
        msg.SetToFormat("Error: Failed to open firewall device %s: %s", FIREWALL_DEVICE_PATH, strerror(errno));
        FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
        return;
    }

    if (ioctl(fd, FIREWALL_ACTIVATE_MODULE) < B_OK) {
        BString msg;
        msg.SetToFormat("Error: Failed to activate firewall module: %s", strerror(errno));
        FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
    } else {
        FirewallLogger::GetInstance()->Log(LOG_INFO, "Firewall module activated.");
        fIsModuleActive = true;
    }
    close(fd);
}

void FirewallCore::DeactivateModule() {
    int fd = open(FIREWALL_DEVICE_PATH, O_RDWR);
    if (fd < 0) {
        BString msg;
        msg.SetToFormat("Error: Failed to open firewall device %s: %s", FIREWALL_DEVICE_PATH, strerror(errno));
        FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
        return;
    }

    if (ioctl(fd, FIREWALL_DEACTIVATE_MODULE) < B_OK) {
        BString msg;
        msg.SetToFormat("Error: Failed to deactivate firewall module: %s", strerror(errno));
        FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
    } else {
        FirewallLogger::GetInstance()->Log(LOG_INFO, "Firewall module deactivated.");
        fIsModuleActive = false;
    }
    close(fd);
}

bool FirewallCore::IsModuleActive() const {
    int fd = open(FIREWALL_DEVICE_PATH, O_RDWR);
    if (fd < 0) {
        BString msg;
        msg.SetToFormat("Error: Failed to open firewall device %s: %s", FIREWALL_DEVICE_PATH, strerror(errno));
        FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
        return false;
    }

    bool active = false;
    if (ioctl(fd, FIREWALL_GET_MODULE_STATUS, &active) < B_OK) {
        BString msg;
        msg.SetToFormat("Error: Failed to get firewall module status: %s", strerror(errno));
        FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
    }
    close(fd);
    return active;
}

bool FirewallCore::IsPacketAllowed(const std::string& ipAddress, const std::string& protocol, const std::string& port) const {
    if (!_IsValidIp(ipAddress)) {
        BString msg;
        msg.SetToFormat("Warning: Invalid IP address format for packet: %s", ipAddress.c_str());
        FirewallLogger::GetInstance()->Log(LOG_WARNING, msg.String());
        return false;
    }
    uint32 packetIpNum = _IpToUInt(ipAddress);

    for (const auto& rule : fFirewallRules) {
        if (rule.type == "ip" && rule.startIpNum == packetIpNum) {
            return rule.allow;
        } else if (rule.type == "range" && packetIpNum >= rule.startIpNum && packetIpNum <= rule.endIpNum) {
            return rule.allow;
        } else if (rule.type == "protocol" && rule.value == protocol) { // Corrected logic
            return rule.allow;
        } else if (rule.type == "port" && rule.value == port) { // Corrected logic
            return rule.allow;
        }
    }
    return false;
}

void FirewallCore::AddFirewallRule(const std::string& ipAddress, bool allow) {
    if (!_IsValidIp(ipAddress)) {
        BString msg;
        msg.SetToFormat("Error: Invalid IP address format for rule: %s", ipAddress.c_str());
        FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
        return;
    }
    FirewallRule newRule;
    newRule.type = "ip";
    newRule.value = ipAddress;
    newRule.startIpNum = _IpToUInt(ipAddress);
    newRule.endValue = "";
    newRule.endIpNum = 0;
    newRule.allow = allow;
    fFirewallRules.push_back(newRule);

    // Send rule to kernel module
    int fd = open(FIREWALL_DEVICE_PATH, O_RDWR);
    if (fd < 0) {
        BString msg;
        msg.SetToFormat("Error: Failed to open firewall device %s: %s", FIREWALL_DEVICE_PATH, strerror(errno));
        FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
    } else {
        firewall_rule_k kRule;
        strncpy(kRule.type, newRule.type.c_str(), sizeof(kRule.type) - 1);
        kRule.type[sizeof(kRule.type) - 1] = '\0';
        strncpy(kRule.value, newRule.value.c_str(), sizeof(kRule.value) - 1);
        kRule.value[sizeof(kRule.value) - 1] = '\0';
        strncpy(kRule.endValue, newRule.endValue.c_str(), sizeof(kRule.endValue) - 1);
        kRule.endValue[sizeof(kRule.endValue) - 1] = '\0';
        kRule.startIpNum = newRule.startIpNum;
        kRule.endIpNum = newRule.endIpNum;
        kRule.allow = newRule.allow;

        if (ioctl(fd, FIREWALL_ADD_RULE, &kRule) < B_OK) {
            BString msg;
            msg.SetToFormat("Error: Failed to add rule to kernel module: %s", strerror(errno));
            FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
        } else {
            BString logMsg;
            logMsg.SetToFormat("Firewall rule added to kernel: Type: %s, Value: %s, Action: %s",
                newRule.type.c_str(), newRule.value.c_str(), (newRule.allow ? "Allow" : "Block"));
            FirewallLogger::GetInstance()->Log(LOG_INFO, logMsg.String());
        }
        close(fd);
    }

    BString logMsg;
    logMsg.SetToFormat("Firewall rule added: Type: %s, Value: %s, Action: %s",
        newRule.type.c_str(), newRule.value.c_str(), (newRule.allow ? "Allow" : "Block"));
    FirewallLogger::GetInstance()->Log(LOG_INFO, logMsg.String());
    SaveRules();
}

void FirewallCore::RemoveFirewallRule(const std::string& valueToRemove) {
    for (auto it = fFirewallRules.begin(); it != fFirewallRules.end(); ++it) {
        if (it->value == valueToRemove || it->endValue == valueToRemove) {
            BString logMsg;
            logMsg.SetToFormat("Firewall rule removed: Type: %s, Value: %s",
                it->type.c_str(), it->value.c_str());

            // Send rule to kernel module for removal
            int fd = open(FIREWALL_DEVICE_PATH, O_RDWR);
            if (fd < 0) {
                BString msg;
                msg.SetToFormat("Error: Failed to open firewall device %s: %s", FIREWALL_DEVICE_PATH, strerror(errno));
                FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
            } else {
                firewall_rule_k kRule;
                strncpy(kRule.type, it->type.c_str(), sizeof(kRule.type) - 1);
                kRule.type[sizeof(kRule.type) - 1] = '\0';
                strncpy(kRule.value, it->value.c_str(), sizeof(kRule.value) - 1);
                kRule.value[sizeof(kRule.value) - 1] = '\0';
                strncpy(kRule.endValue, it->endValue.c_str(), sizeof(kRule.endValue) - 1);
                kRule.endValue[sizeof(kRule.endValue) - 1] = '\0';
                kRule.startIpNum = it->startIpNum;
                kRule.endIpNum = it->endIpNum;
                kRule.allow = it->allow;

                if (ioctl(fd, FIREWALL_REMOVE_RULE, &kRule) < B_OK) {
                    BString msg;
                    msg.SetToFormat("Error: Failed to remove rule from kernel module: %s", strerror(errno));
                    FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
                } else {
                    BString logMsgKernel;
                    logMsgKernel.SetToFormat("Firewall rule removed from kernel: Type: %s, Value: %s",
                        it->type.c_str(), it->value.c_str());
                    FirewallLogger::GetInstance()->Log(LOG_INFO, logMsgKernel.String());
                }
                close(fd);
            }

            fFirewallRules.erase(it);
            FirewallLogger::GetInstance()->Log(LOG_INFO, logMsg.String());
            SaveRules();
            return;
        }
    }
    FirewallLogger::GetInstance()->Log(LOG_WARNING, "Firewall rule not found for the given value.");
}

void FirewallCore::ClearFirewallRules() {
    fFirewallRules.clear();

    // Send clear command to kernel module
    int fd = open(FIREWALL_DEVICE_PATH, O_RDWR);
    if (fd < 0) {
        BString msg;
        msg.SetToFormat("Error: Failed to open firewall device %s: %s", FIREWALL_DEVICE_PATH, strerror(errno));
        FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
    } else {
        if (ioctl(fd, FIREWALL_CLEAR_RULES) < B_OK) {
            BString msg;
            msg.SetToFormat("Error: Failed to clear rules in kernel module: %s", strerror(errno));
            FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
        } else {
            FirewallLogger::GetInstance()->Log(LOG_INFO, "All firewall rules cleared in kernel.");
        }
        close(fd);
    }

    FirewallLogger::GetInstance()->Log(LOG_INFO, "All firewall rules cleared. No active filtering.");
    SaveRules();
}

const std::vector<FirewallRule>& FirewallCore::GetFirewallRules() const {
    return fFirewallRules;
}

size_t FirewallCore::CountFirewallRules() const {
    return fFirewallRules.size();
}

void FirewallCore::SearchFirewallRule(const std::string& searchValue) const {
    for (const auto& rule : fFirewallRules) {
        if (rule.value == searchValue || rule.endValue == searchValue) {
            std::string action = rule.allow ? "Allow" : "Block";
            BString msg;
            msg.SetToFormat("Firewall rule found - Type: %s, Value: %s", rule.type.c_str(), rule.value.c_str());
            if (!rule.endValue.empty()) {
                msg << " - " << rule.endValue.c_str();
            }
            msg << ", Action: " << action.c_str();
            FirewallLogger::GetInstance()->Log(LOG_INFO, msg.String());
            return;
        }
    }
    FirewallLogger::GetInstance()->Log(LOG_INFO, "No firewall rule found for the given value.");
}

void FirewallCore::BlockAllTraffic() {
    fFirewallRules.clear();
    // This is a placeholder rule. A real implementation would need a more robust way to handle this.
    FirewallLogger::GetInstance()->Log(LOG_INFO, "All traffic blocked. Firewall rules updated.");
    SaveRules();
}

void FirewallCore::AllowAllTraffic() {
    fFirewallRules.clear();
    FirewallLogger::GetInstance()->Log(LOG_INFO, "All traffic allowed. Firewall rules updated.");
    SaveRules();
}

void FirewallCore::BlockTrafficFromRange(const std::string& startIp, const std::string& endIp) {
    if (!_IsValidIp(startIp) || !_IsValidIp(endIp)) {
        BString msg;
        msg.SetToFormat("Error: Invalid IP address format for range: %s - %s", startIp.c_str(), endIp.c_str());
        FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
        return;
    }
    uint32 startIpNum = _IpToUInt(startIp);
    uint32 endIpNum = _IpToUInt(endIp);

    if (startIpNum > endIpNum) {
        BString msg;
        msg.SetToFormat("Error: Start IP cannot be greater than End IP for range: %s - %s", startIp.c_str(), endIp.c_str());
        FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
        return;
    }

    FirewallRule newRule;
    newRule.type = "range";
    newRule.value = startIp;
    newRule.endValue = endIp;
    newRule.startIpNum = startIpNum;
    newRule.endIpNum = endIpNum;
    newRule.allow = false;
    fFirewallRules.push_back(newRule);

    // Send rule to kernel module
    int fd = open(FIREWALL_DEVICE_PATH, O_RDWR);
    if (fd < 0) {
        BString msg;
        msg.SetToFormat("Error: Failed to open firewall device %s: %s", FIREWALL_DEVICE_PATH, strerror(errno));
        FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
    } else {
        firewall_rule_k kRule;
        strncpy(kRule.type, newRule.type.c_str(), sizeof(kRule.type) - 1);
        kRule.type[sizeof(kRule.type) - 1] = '\0';
        strncpy(kRule.value, newRule.value.c_str(), sizeof(kRule.value) - 1);
        kRule.value[sizeof(kRule.value) - 1] = '\0';
        strncpy(kRule.endValue, newRule.endValue.c_str(), sizeof(kRule.endValue) - 1);
        kRule.endValue[sizeof(kRule.endValue) - 1] = '\0';
        kRule.startIpNum = newRule.startIpNum;
        kRule.endIpNum = newRule.endIpNum;
        kRule.allow = newRule.allow;

        if (ioctl(fd, FIREWALL_ADD_RULE, &kRule) < B_OK) {
            BString msg;
            msg.SetToFormat("Error: Failed to add range rule to kernel module: %s", strerror(errno));
            FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
        } else {
            BString logMsgKernel;
            logMsgKernel.SetToFormat("Firewall range rule added to kernel: %s - %s, Action: %s",
                newRule.value.c_str(), newRule.endValue.c_str(), (newRule.allow ? "Allow" : "Block"));
            FirewallLogger::GetInstance()->Log(LOG_INFO, logMsgKernel.String());
        }
        close(fd);
    }

    BString msg;
    msg.SetToFormat("Blocked traffic from IP range %s to %s. Firewall rules updated.", startIp.c_str(), endIp.c_str());
    FirewallLogger::GetInstance()->Log(LOG_INFO, msg.String());
    SaveRules();
}

void FirewallCore::AllowTrafficFromRange(const std::string& startIp, const std::string& endIp) {
    if (!_IsValidIp(startIp) || !_IsValidIp(endIp)) {
        BString msg;
        msg.SetToFormat("Error: Invalid IP address format for range: %s - %s", startIp.c_str(), endIp.c_str());
        FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
        return;
    }
    uint32 startIpNum = _IpToUInt(startIp);
    uint32 endIpNum = _IpToUInt(endIp);

    if (startIpNum > endIpNum) {
        BString msg;
        msg.SetToFormat("Error: Start IP cannot be greater than End IP for range: %s - %s", startIp.c_str(), endIp.c_str());
        FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
        return;
    }

    FirewallRule newRule;
    newRule.type = "range";
    newRule.value = startIp;
    newRule.endValue = endIp;
    newRule.startIpNum = startIpNum;
    newRule.endIpNum = endIpNum;
    newRule.allow = true;
    fFirewallRules.push_back(newRule);

    // Send rule to kernel module
    int fd = open(FIREWALL_DEVICE_PATH, O_RDWR);
    if (fd < 0) {
        BString msg;
        msg.SetToFormat("Error: Failed to open firewall device %s: %s", FIREWALL_DEVICE_PATH, strerror(errno));
        FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
    } else {
        firewall_rule_k kRule;
        strncpy(kRule.type, newRule.type.c_str(), sizeof(kRule.type) - 1);
        kRule.type[sizeof(kRule.type) - 1] = '\0';
        strncpy(kRule.value, newRule.value.c_str(), sizeof(kRule.value) - 1);
        kRule.value[sizeof(kRule.value) - 1] = '\0';
        strncpy(kRule.endValue, newRule.endValue.c_str(), sizeof(kRule.endValue) - 1);
        kRule.endValue[sizeof(kRule.endValue) - 1] = '\0';
        kRule.startIpNum = newRule.startIpNum;
        kRule.endIpNum = newRule.endIpNum;
        kRule.allow = newRule.allow;

        if (ioctl(fd, FIREWALL_ADD_RULE, &kRule) < B_OK) {
            BString msg;
            msg.SetToFormat("Error: Failed to add range rule to kernel module: %s", strerror(errno));
            FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
        } else {
            BString logMsgKernel;
            logMsgKernel.SetToFormat("Firewall range rule added to kernel: %s - %s, Action: %s",
                newRule.value.c_str(), newRule.endValue.c_str(), (newRule.allow ? "Allow" : "Block"));
            FirewallLogger::GetInstance()->Log(LOG_INFO, logMsgKernel.String());
        }
        close(fd);
    }

    BString msg;
    msg.SetToFormat("Allowed traffic from IP range %s to %s. Firewall rules updated.", startIp.c_str(), endIp.c_str());
    FirewallLogger::GetInstance()->Log(LOG_INFO, msg.String());
    SaveRules();
}

void FirewallCore::BlockTrafficByProtocol(const std::string& protocol) {
    if (protocol.empty()) {
        FirewallLogger::GetInstance()->Log(LOG_ERROR, "Error: Protocol cannot be empty.");
        return;
    }
    FirewallRule newRule;
    newRule.type = "protocol";
    newRule.value = protocol;
    newRule.allow = false;
    fFirewallRules.push_back(newRule);

    // Send rule to kernel module
    int fd = open(FIREWALL_DEVICE_PATH, O_RDWR);
    if (fd < 0) {
        BString msg;
        msg.SetToFormat("Error: Failed to open firewall device %s: %s", FIREWALL_DEVICE_PATH, strerror(errno));
        FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
    } else {
        firewall_rule_k kRule;
        strncpy(kRule.type, newRule.type.c_str(), sizeof(kRule.type) - 1);
        kRule.type[sizeof(kRule.type) - 1] = '\0';
        strncpy(kRule.value, newRule.value.c_str(), sizeof(kRule.value) - 1);
        kRule.value[sizeof(kRule.value) - 1] = '\0';
        strncpy(kRule.endValue, newRule.endValue.c_str(), sizeof(kRule.endValue) - 1);
        kRule.endValue[sizeof(kRule.endValue) - 1] = '\0';
        kRule.startIpNum = newRule.startIpNum;
        kRule.endIpNum = newRule.endIpNum;
        kRule.allow = newRule.allow;

        if (ioctl(fd, FIREWALL_ADD_RULE, &kRule) < B_OK) {
            BString msg;
            msg.SetToFormat("Error: Failed to add protocol rule to kernel module: %s", strerror(errno));
            FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
        } else {
            BString logMsgKernel;
            logMsgKernel.SetToFormat("Firewall protocol rule added to kernel: %s, Action: %s",
                newRule.value.c_str(), (newRule.allow ? "Allow" : "Block"));
            FirewallLogger::GetInstance()->Log(LOG_INFO, logMsgKernel.String());
        }
        close(fd);
    }

    BString msg;
    msg.SetToFormat("Blocked traffic for protocol %s. Firewall rules updated.", protocol.c_str());
    FirewallLogger::GetInstance()->Log(LOG_INFO, msg.String());
    SaveRules();
}

void FirewallCore::AllowTrafficByProtocol(const std::string& protocol) {
    if (protocol.empty()) {
        FirewallLogger::GetInstance()->Log(LOG_ERROR, "Error: Protocol cannot be empty.");
        return;
    }
    FirewallRule newRule;
    newRule.type = "protocol";
    newRule.value = protocol;
    newRule.allow = true;
    fFirewallRules.push_back(newRule);

    // Send rule to kernel module
    int fd = open(FIREWALL_DEVICE_PATH, O_RDWR);
    if (fd < 0) {
        BString msg;
        msg.SetToFormat("Error: Failed to open firewall device %s: %s", FIREWALL_DEVICE_PATH, strerror(errno));
        FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
    } else {
        firewall_rule_k kRule;
        strncpy(kRule.type, newRule.type.c_str(), sizeof(kRule.type) - 1);
        kRule.type[sizeof(kRule.type) - 1] = '\0';
        strncpy(kRule.value, newRule.value.c_str(), sizeof(kRule.value) - 1);
        kRule.value[sizeof(kRule.value) - 1] = '\0';
        strncpy(kRule.endValue, newRule.endValue.c_str(), sizeof(kRule.endValue) - 1);
        kRule.endValue[sizeof(kRule.endValue) - 1] = '\0';
        kRule.startIpNum = newRule.startIpNum;
        kRule.endIpNum = newRule.endIpNum;
        kRule.allow = newRule.allow;

        if (ioctl(fd, FIREWALL_ADD_RULE, &kRule) < B_OK) {
            BString msg;
            msg.SetToFormat("Error: Failed to add protocol rule to kernel module: %s", strerror(errno));
            FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
        } else {
            BString logMsgKernel;
            logMsgKernel.SetToFormat("Firewall protocol rule added to kernel: %s, Action: %s",
                newRule.value.c_str(), (newRule.allow ? "Allow" : "Block"));
            FirewallLogger::GetInstance()->Log(LOG_INFO, logMsgKernel.String());
        }
        close(fd);
    }

    BString msg;
    msg.SetToFormat("Allowed traffic for protocol %s. Firewall rules updated.", protocol.c_str());
    FirewallLogger::GetInstance()->Log(LOG_INFO, msg.String());
    SaveRules();
}

void FirewallCore::BlockTrafficByPort(const std::string& port) {
    try {
        int portNum = std::stoi(port);
        if (portNum < 0 || portNum > 65535) {
            FirewallLogger::GetInstance()->Log(LOG_ERROR, "Error: Invalid port number. Must be between 0 and 65535.");
            return;
        }
    } catch (const std::exception& e) {
        BString msg;
        msg.SetToFormat("Error: Invalid port number format: %s", port.c_str());
        FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
        return;
    }

    FirewallRule newRule;
    newRule.type = "port";
    newRule.value = port;
    newRule.allow = false;
    fFirewallRules.push_back(newRule);

    // Send rule to kernel module
    int fd = open(FIREWALL_DEVICE_PATH, O_RDWR);
    if (fd < 0) {
        BString msg;
        msg.SetToFormat("Error: Failed to open firewall device %s: %s", FIREWALL_DEVICE_PATH, strerror(errno));
        FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
    } else {
        firewall_rule_k kRule;
        strncpy(kRule.type, newRule.type.c_str(), sizeof(kRule.type) - 1);
        kRule.type[sizeof(kRule.type) - 1] = '\0';
        strncpy(kRule.value, newRule.value.c_str(), sizeof(kRule.value) - 1);
        kRule.value[sizeof(kRule.value) - 1] = '\0';
        strncpy(kRule.endValue, newRule.endValue.c_str(), sizeof(kRule.endValue) - 1);
        kRule.endValue[sizeof(kRule.endValue) - 1] = '\0';
        kRule.startIpNum = newRule.startIpNum;
        kRule.endIpNum = newRule.endIpNum;
        kRule.allow = newRule.allow;

        if (ioctl(fd, FIREWALL_ADD_RULE, &kRule) < B_OK) {
            BString msg;
            msg.SetToFormat("Error: Failed to add port rule to kernel module: %s", strerror(errno));
            FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
        } else {
            BString logMsgKernel;
            logMsgKernel.SetToFormat("Firewall port rule added to kernel: %s, Action: %s",
                newRule.value.c_str(), (newRule.allow ? "Allow" : "Block"));
            FirewallLogger::GetInstance()->Log(LOG_INFO, logMsgKernel.String());
        }
        close(fd);
    }

    BString msg;
    msg.SetToFormat("Blocked traffic for port %s. Firewall rules updated.", port.c_str());
    FirewallLogger::GetInstance()->Log(LOG_INFO, msg.String());
    SaveRules();
}

void FirewallCore::AllowTrafficByPort(const std::string& port) {
    try {
        int portNum = std::stoi(port);
        if (portNum < 0 || portNum > 65535) {
            FirewallLogger::GetInstance()->Log(LOG_ERROR, "Error: Invalid port number. Must be between 0 and 65535.");
            return;
        }
    } catch (const std::exception& e) {
        BString msg;
        msg.SetToFormat("Error: Invalid port number format: %s", port.c_str());
        FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
        return;
    }

    FirewallRule newRule;
    newRule.type = "port";
    newRule.value = port;
    newRule.allow = true;
    fFirewallRules.push_back(newRule);

    // Send rule to kernel module
    int fd = open(FIREWALL_DEVICE_PATH, O_RDWR);
    if (fd < 0) {
        BString msg;
        msg.SetToFormat("Error: Failed to open firewall device %s: %s", FIREWALL_DEVICE_PATH, strerror(errno));
        FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
    } else {
        firewall_rule_k kRule;
        strncpy(kRule.type, newRule.type.c_str(), sizeof(kRule.type) - 1);
        kRule.type[sizeof(kRule.type) - 1] = '\0';
        strncpy(kRule.value, newRule.value.c_str(), sizeof(kRule.value) - 1);
        kRule.value[sizeof(kRule.value) - 1] = '\0';
        strncpy(kRule.endValue, newRule.endValue.c_str(), sizeof(kRule.endValue) - 1);
        kRule.endValue[sizeof(kRule.endValue) - 1] = '\0';
        kRule.startIpNum = newRule.startIpNum;
        kRule.endIpNum = newRule.endIpNum;
        kRule.allow = newRule.allow;

        if (ioctl(fd, FIREWALL_ADD_RULE, &kRule) < B_OK) {
            BString msg;
            msg.SetToFormat("Error: Failed to add port rule to kernel module: %s", strerror(errno));
            FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
        } else {
            BString logMsgKernel;
            logMsgKernel.SetToFormat("Firewall port rule added to kernel: %s, Action: %s",
                newRule.value.c_str(), (newRule.allow ? "Allow" : "Block"));
            FirewallLogger::GetInstance()->Log(LOG_INFO, logMsgKernel.String());
        }
        close(fd);
    }

    BString msg;
    msg.SetToFormat("Allowed traffic for port %s. Firewall rules updated.", port.c_str());
    FirewallLogger::GetInstance()->Log(LOG_INFO, msg.String());
    SaveRules();
}

void FirewallCore::SaveRules() {
    std::ofstream outFile(GetRulesFilePath());
    if (outFile.is_open()) {
        outFile << "[" << std::endl;
        for (size_t i = 0; i < fFirewallRules.size(); ++i) {
            const auto& rule = fFirewallRules[i];
            outFile << "    {\"type\": \"" << rule.type << "\",\n";
            outFile << "        \"value\": \"" << rule.value << "\",\n";
            outFile << "        \"endValue\": \"" << rule.endValue << "\",\n";
            outFile << "        \"startIpNum\": " << rule.startIpNum << ",\n";
            outFile << "        \"endIpNum\": " << rule.endIpNum << ",\n";
            outFile << "        \"allow\": " << (rule.allow ? "true" : "false") << std::endl;
            outFile << "    }";
            if (i < fFirewallRules.size() - 1) {
                outFile << ",";
            }
            outFile << std::endl;
        }
        outFile << "]" << std::endl;
        outFile.close();
        BString msg;
        msg.SetToFormat("Firewall rules saved to %s", GetRulesFilePath().c_str());
        FirewallLogger::GetInstance()->Log(LOG_INFO, msg.String());
    } else {
        BString msg;
        msg.SetToFormat("Error: Unable to save firewall rules to %s", GetRulesFilePath().c_str());
        FirewallLogger::GetInstance()->Log(LOG_ERROR, msg.String());
    }
}

void FirewallCore::LoadRules() {
    fFirewallRules.clear();
    std::ifstream inFile(GetRulesFilePath());
    if (inFile.is_open()) {
        std::string line;
        std::string jsonContent;
        while (std::getline(inFile, line)) {
            jsonContent += line;
        }
        inFile.close();

        // Basic JSON parsing (manual for simplicity)
        // This assumes a very specific, well-formed JSON structure.
        size_t pos = 0;
        while ((pos = jsonContent.find("{ ", pos)) != std::string::npos) {
            size_t endPos = jsonContent.find("}", pos);
            if (endPos == std::string::npos) break;

            std::string ruleJson = jsonContent.substr(pos, endPos - pos + 1);
            FirewallRule rule;

            // Parse type
            size_t typeStart = ruleJson.find("\"type\": \"") + 9;
            size_t typeEnd = ruleJson.find("\"", typeStart);
            rule.type = ruleJson.substr(typeStart, typeEnd - typeStart);

            // Parse value
            size_t valueStart = ruleJson.find("\"value\": \"") + 10;
            size_t valueEnd = ruleJson.find("\"", valueStart);
            rule.value = ruleJson.substr(valueStart, valueEnd - valueStart);

            // Parse endValue
            size_t endValueStart = ruleJson.find("\"endValue\": \"") + 13;
            size_t endValueEnd = ruleJson.find("\"", endValueStart);
            rule.endValue = ruleJson.substr(endValueStart, endValueEnd - endValueStart);

            // Parse startIpNum
            size_t startIpNumStart = ruleJson.find("\"startIpNum\": ") + 16;
            size_t startIpNumEnd = ruleJson.find(",", startIpNumStart);
            rule.startIpNum = std::stoul(ruleJson.substr(startIpNumStart, startIpNumEnd - startIpNumStart));

            // Parse endIpNum
            size_t endIpNumStart = ruleJson.find("\"endIpNum\": ") + 14;
            size_t endIpNumEnd = ruleJson.find(",", endIpNumStart);
            rule.endIpNum = std::stoul(ruleJson.substr(endIpNumStart, endIpNumEnd - endIpNumStart));

            // Parse allow
            size_t allowStart = ruleJson.find("\"allow\": ") + 10;
            size_t allowEnd = ruleJson.find_first_of("\n}", allowStart);
            std::string allowStr = ruleJson.substr(allowStart, allowEnd - allowStart);
            rule.allow = (allowStr == "true");

            fFirewallRules.push_back(rule);
            pos = endPos + 1;
        } // Closing brace for while loop

        BString msg;
        msg.SetToFormat("Firewall rules loaded from %s", GetRulesFilePath().c_str());
        FirewallLogger::GetInstance()->Log(LOG_INFO, msg.String());
    } else {
        BString msg;
        msg.SetToFormat("No existing firewall rules file found at %s. Starting with empty rules.", GetRulesFilePath().c_str());
        FirewallLogger::GetInstance()->Log(LOG_WARNING, msg.String());
    }
}
