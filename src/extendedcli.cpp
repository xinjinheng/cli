#include "cli/extendedcli.h"
#include "cli/basicnlpparser.h"
#include "cli/rbacpermissionmanager.h"
#include "cli/tracemanager.h"
#include "cli/sandboxmanager.h"
#include "cli/distributedmanager.h"

namespace cli {

ExtendedCli::ExtendedCli(std::unique_ptr<Menu> _rootMenu, std::unique_ptr<HistoryStorage> historyStorage)
    : Cli(std::move(_rootMenu), std::move(historyStorage)),
      nlpParser_(std::make_unique<BasicNLPParser>()),
      permissionManager_(std::make_unique<RBACPermissionManager>()),
      traceManager_(std::make_unique<TraceManagerImpl>()),
      sandboxManager_(std::make_unique<SandboxManagerImpl>()),
      distributedManager_(std::make_unique<DistributedManagerImpl>())
{}

ExtendedCli::~ExtendedCli() {}

bool ExtendedCli::ExecuteCommand(const std::string& commandLine, std::ostream& out) {
    // Step 1: Parse natural language if available
    std::string parsedCommand = ParseNaturalLanguage(commandLine);
    
    // Step 2: Split command into tokens
    auto tokens = detail::split(parsedCommand, ' ');
    if (tokens.empty()) {
        return true;
    }
    
    std::string command = tokens[0];
    std::vector<std::string> params(tokens.begin() + 1, tokens.end());
    
    // Step 3: Check permissions (default user: "default")
    if (!CheckPermission("default", command, params)) {
        out << "Permission denied" << std::endl;
        return false;
    }
    
    // Step 4: Start trace
    StartTrace(command, params);
    
    // Step 5: Execute in sandbox
    bool success = false;
    std::string result;
    
    auto executeFunc = [&]() {
        std::ostringstream oss;
        success = Cli::ExecuteCommand(command, params, oss);
        result = oss.str();
    };
    
    ExecuteInSandbox(executeFunc, command);
    
    // Step 6: End trace
    EndTrace(command, success, result);
    
    // Step 7: Output result
    out << result;
    
    return success;
}

void ExtendedCli::SetNLPParser(std::unique_ptr<NLPParser> parser) {
    nlpParser_ = std::move(parser);
}

std::string ExtendedCli::ParseNaturalLanguage(const std::string& naturalLang) const {
    if (nlpParser_) {
        return nlpParser_->Parse(naturalLang);
    }
    return naturalLang; // Fallback to original string if no parser
}

void ExtendedCli::SetPermissionManager(std::unique_ptr<PermissionManager> manager) {
    permissionManager_ = std::move(manager);
}

bool ExtendedCli::CheckPermission(const std::string& username, const std::string& command, const std::vector<std::string>& params) const {
    if (permissionManager_) {
        return permissionManager_->CheckPermission(username, command, params);
    }
    return true; // Allow all if no permission manager
}

void ExtendedCli::SetTraceManager(std::unique_ptr<TraceManager> manager) {
    traceManager_ = std::move(manager);
}

void ExtendedCli::StartTrace(const std::string& command, const std::vector<std::string>& params) {
    if (traceManager_) {
        traceManager_->StartTrace(command, params);
    }
}

void ExtendedCli::EndTrace(const std::string& command, bool success, const std::string& result) {
    if (traceManager_) {
        traceManager_->EndTrace(command, success, result);
    }
}

void ExtendedCli::SetSandboxManager(std::unique_ptr<SandboxManager> manager) {
    sandboxManager_ = std::move(manager);
}

bool ExtendedCli::ExecuteInSandbox(const std::function<void()>& func, const std::string& command) {
    if (sandboxManager_) {
        return sandboxManager_->ExecuteInSandbox(func, command);
    }
    func(); // Execute without sandbox if no manager
    return true;
}

void ExtendedCli::SetDistributedManager(std::unique_ptr<DistributedManager> manager) {
    distributedManager_ = std::move(manager);
}

std::string ExtendedCli::ExecuteDistributed(const std::string& command, const std::vector<std::string>& params) {
    if (distributedManager_) {
        return distributedManager_->ExecuteDistributed(command, params);
    }
    return "Distributed execution not available";
}

} // namespace cli