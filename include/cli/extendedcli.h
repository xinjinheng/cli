#ifndef CLI_EXTENDEDCLI_H
#define CLI_EXTENDEDCLI_H

#include "cli.h"
#include <unordered_map>
#include <vector>
#include <string>
#include <memory>
#include <functional>

namespace cli {

// Forward declarations
class NLPParser;
class PermissionManager;
class TraceManager;
class SandboxManager;
class DistributedManager;

/**
 * Extended CLI class with advanced features:
 * - NLP-based command parsing
 * - Role-based access control
 * - Command execution tracing
 * - Dynamic sandboxing
 * - Distributed command execution
 */
class ExtendedCli : public Cli {
public:
    ExtendedCli(std::unique_ptr<Menu> _rootMenu, 
                std::unique_ptr<HistoryStorage> historyStorage = std::make_unique<VolatileHistoryStorage>());
    
    ~ExtendedCli() override;
    
    // Enhanced ExecuteCommand with all features
    bool ExecuteCommand(const std::string& commandLine, std::ostream& out = cout()) override;
    
    // NLP parsing functionality
    void SetNLPParser(std::unique_ptr<NLPParser> parser);
    std::string ParseNaturalLanguage(const std::string& naturalLang) const;
    
    // Permission management
    void SetPermissionManager(std::unique_ptr<PermissionManager> manager);
    bool CheckPermission(const std::string& username, const std::string& command, const std::vector<std::string>& params) const;
    
    // Trace management
    void SetTraceManager(std::unique_ptr<TraceManager> manager);
    void StartTrace(const std::string& command, const std::vector<std::string>& params);
    void EndTrace(const std::string& command, bool success, const std::string& result = "");
    
    // Sandbox management
    void SetSandboxManager(std::unique_ptr<SandboxManager> manager);
    bool ExecuteInSandbox(const std::function<void()>& func, const std::string& command);
    
    // Distributed management
    void SetDistributedManager(std::unique_ptr<DistributedManager> manager);
    std::string ExecuteDistributed(const std::string& command, const std::vector<std::string>& params);
    
private:
    std::unique_ptr<NLPParser> nlpParser_;
    std::unique_ptr<PermissionManager> permissionManager_;
    std::unique_ptr<TraceManager> traceManager_;
    std::unique_ptr<SandboxManager> sandboxManager_;
    std::unique_ptr<DistributedManager> distributedManager_;
};

/**
 * NLP Parser interface for natural language to CLI command conversion
 */
class NLPParser {
public:
    virtual ~NLPParser() = default;
    virtual std::string Parse(const std::string& naturalLang) const = 0;
    virtual void AddSynonym(const std::string& word, const std::string& synonym) = 0;
    virtual void AddContext(const std::string& context, const std::string& command) = 0;
};

/**
 * Permission Manager interface for role-based access control
 */
class PermissionManager {
public:
    virtual ~PermissionManager() = default;
    virtual bool CheckPermission(const std::string& username, const std::string& command, const std::vector<std::string>& params) const = 0;
    virtual void AddPermissionRule(const std::string& role, const std::string& command, const std::string& resource, bool allowed) = 0;
    virtual void AssignRole(const std::string& username, const std::string& role) = 0;
};

/**
 * Trace Manager interface for command execution tracing
 */
class TraceManager {
public:
    virtual ~TraceManager() = default;
    virtual void StartTrace(const std::string& command, const std::vector<std::string>& params) = 0;
    virtual void EndTrace(const std::string& command, bool success, const std::string& result = "") = 0;
    virtual std::string GetTrace(const std::string& traceId) const = 0;
    virtual std::vector<std::string> SearchTraces(const std::string& keyword) const = 0;
};

/**
 * Sandbox Manager interface for dynamic sandboxing
 */
class SandboxManager {
public:
    virtual ~SandboxManager() = default;
    virtual bool ExecuteInSandbox(const std::function<void()>& func, const std::string& command) = 0;
    virtual void SetResourceLimit(const std::string& resource, size_t limit) = 0;
    virtual void AddToWhitelist(const std::string& path) = 0;
};

/**
 * Distributed Manager interface for distributed command execution
 */
class DistributedManager {
public:
    virtual ~DistributedManager() = default;
    virtual std::string ExecuteDistributed(const std::string& command, const std::vector<std::string>& params) = 0;
    virtual void AddNode(const std::string& nodeId, const std::string& address) = 0;
    virtual void RemoveNode(const std::string& nodeId) = 0;
    virtual std::vector<std::string> GetNodeStatus() const = 0;
};

} // namespace cli

#endif // CLI_EXTENDEDCLI_H