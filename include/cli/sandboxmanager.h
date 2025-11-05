#ifndef CLI_SANDBOXMANAGER_H
#define CLI_SANDBOXMANAGER_H

#include "extendedcli.h"
#include <string>
#include <vector>
#include <unordered_set>
#include <memory>
#include <mutex>

#ifdef _WIN32
#include <windows.h>
#endif

namespace cli {

/**
 * Sandbox configuration
 */
struct SandboxConfig {
    size_t memoryLimitMB; // Memory limit in MB
    int cpuUsageLimit;    // CPU usage limit in percentage (0-100)
    std::unordered_set<std::string> allowedDirectories;
    std::unordered_set<std::string> allowedCommands;
    bool allowNetworkAccess; // Whether to allow network access
    
    SandboxConfig() : memoryLimitMB(1024), cpuUsageLimit(50), allowNetworkAccess(false) {}
};

/**
 * Sandbox Manager for command execution isolation
 * Supports:
 * - Memory limits
 * - CPU usage limits
 * - File system access control
 * - Network access control
 * - Fast sandbox creation
 */
class SandboxManagerImpl : public SandboxManager {
public:
    SandboxManagerImpl();
    ~SandboxManagerImpl() override;
    
    void StartSandbox(const SandboxConfig& config) override;
    void ApplyResourceLimits() override;
    bool ExecuteInSandbox(const std::string& command, const std::vector<std::string>& params, std::string& result) override;
    void CleanupSandbox() override;
    
    // Additional features
    void SetDefaultConfig(const SandboxConfig& config);
    SandboxConfig GetDefaultConfig() const;
    
private:
    mutable std::mutex mutex_;
    SandboxConfig currentConfig_;
    SandboxConfig defaultConfig_;
    
#ifdef _WIN32
    HANDLE jobHandle_; // Windows Job Object for resource management
#endif
    
    bool IsCommandAllowed(const std::string& command) const;
    bool IsPathAllowed(const std::string& path) const;
    bool ApplyWindowsResourceLimits();
    bool ApplyLinuxResourceLimits();
};

} // namespace cli

#endif // CLI_SANDBOXMANAGER_H