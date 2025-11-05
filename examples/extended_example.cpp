#include "cli/cli.h"
#include "cli/extendedcli.h"
#include "cli/basicnlpparser.h"
#include "cli/rbacpermissionmanager.h"
#include "cli/tracemanager.h"
#include "cli/sandboxmanager.h"
#include "cli/distributedmanager.h"
#include <iostream>
#include <vector>
#include <string>

int main() {
    // Create a basic menu
    cli::Menu rootMenu("extended_cli");
    
    // Add some commands
    rootMenu.Insert("list", [](std::ostream& out, const std::vector<std::string>& args) {
        out << "Listing files...\n";
        return true;
    }, "List files");
    
    rootMenu.Insert("delete", [](std::ostream& out, const std::vector<std::string>& args) {
        if (args.empty()) {
            out << "Usage: delete <file>\n";
            return false;
        }
        out << "Deleting file: " << args[0] << "\n";
        return true;
    }, "Delete a file");
    
    rootMenu.Insert("copy", [](std::ostream& out, const std::vector<std::string>& args) {
        if (args.size() < 2) {
            out << "Usage: copy <source> <destination>\n";
            return false;
        }
        out << "Copying " << args[0] << " to " << args[1] << "\n";
        return true;
    }, "Copy files");
    
    // Create ExtendedCli
    cli::ExtendedCli extendedCli(rootMenu);
    
    // Configure NLP Parser
    std::unique_ptr<cli::NLPParser> nlpParser = std::make_unique<cli::BasicNLPParser>();
    extendedCli.SetNLPParser(std::move(nlpParser));
    
    // Configure Permission Manager
    std::unique_ptr<cli::PermissionManager> permManager = std::make_unique<cli::RBACPermissionManager>();
    auto rbacManager = static_cast<cli::RBACPermissionManager*>(permManager.get());
    
    // Define permissions
    rbacManager->AddPermissionRule("user", "list", ".*");
    rbacManager->AddPermissionRule("admin", "delete", ".*");
    rbacManager->AddPermissionRule("admin", "copy", ".*");
    
    // Assign roles
    rbacManager->AssignRole("user1", "user");
    rbacManager->AssignRole("admin1", "admin");
    
    extendedCli.SetPermissionManager(std::move(permManager));
    extendedCli.SetCurrentUser("admin1");
    
    // Configure Trace Manager
    std::unique_ptr<cli::TraceManager> traceManager = std::make_unique<cli::TraceManagerImpl>();
    extendedCli.SetTraceManager(std::move(traceManager));
    
    // Configure Sandbox Manager
    std::unique_ptr<cli::SandboxManager> sandboxManager = std::make_unique<cli::SandboxManagerImpl>();
    cli::SandboxConfig sandboxConfig;
    sandboxConfig.memoryLimitMB = 512;
    sandboxConfig.cpuUsageLimit = 30;
    sandboxConfig.allowNetworkAccess = false;
    sandboxConfig.allowedCommands.insert("list");
    sandboxConfig.allowedCommands.insert("delete");
    sandboxConfig.allowedCommands.insert("copy");
    
    auto sandboxManagerImpl = static_cast<cli::SandboxManagerImpl*>(sandboxManager.get());
    sandboxManagerImpl->SetDefaultConfig(sandboxConfig);
    
    extendedCli.SetSandboxManager(std::move(sandboxManager));
    
    // Configure Distributed Manager
    std::unique_ptr<cli::DistributedManager> distManager = std::make_unique<cli::DistributedManagerImpl>();
    auto distManagerImpl = static_cast<cli::DistributedManagerImpl*>(distManager.get());
    
    // Register some nodes
    distManagerImpl->RegisterNode("node1", "localhost", 8080);
    distManagerImpl->RegisterNode("node2", "localhost", 8081);
    distManagerImpl->RegisterNode("node3", "localhost", 8082);
    
    // Set retry policy
    distManagerImpl->SetRetryPolicy(3, 2.0);
    distManagerImpl->SetAtomicExecution(true);
    
    extendedCli.SetDistributedManager(std::move(distManager));
    
    // Test NLP parsing
    std::cout << "=== Testing NLP Parsing ===\n";
    
    std::string nlpInput1 = "show me all files";
    std::string command1 = extendedCli.ParseNLP(nlpInput1);
    std::cout << "NLP Input: '" << nlpInput1 << "' -> Command: '" << command1 << "'\n";
    
    std::string nlpInput2 = "remove file.txt";
    std::string command2 = extendedCli.ParseNLP(nlpInput2);
    std::cout << "NLP Input: '" << nlpInput2 << "' -> Command: '" << command2 << "'\n";
    
    std::string nlpInput3 = "copy data.txt backup.txt";
    std::string command3 = extendedCli.ParseNLP(nlpInput3);
    std::cout << "NLP Input: '" << nlpInput3 << "' -> Command: '" << command3 << "'\n";
    
    // Test Permission Check
    std::cout << "\n=== Testing Permission Check ===\n";
    
    extendedCli.SetCurrentUser("user1");
    bool canDelete = extendedCli.CheckPermission("delete", "file.txt");
    std::cout << "User 'user1' can delete files: " << (canDelete ? "Yes" : "No") << "\n";
    
    extendedCli.SetCurrentUser("admin1");
    canDelete = extendedCli.CheckPermission("delete", "file.txt");
    std::cout << "User 'admin1' can delete files: " << (canDelete ? "Yes" : "No") << "\n";
    
    // Test Trace Manager
    std::cout << "\n=== Testing Trace Manager ===\n";
    
    extendedCli.ExecuteCommand("list");
    extendedCli.ExecuteCommand("delete file.txt");
    
    // Test Distributed Execution
    std::cout << "\n=== Testing Distributed Execution ===\n";
    
    std::string distResult = extendedCli.ExecuteCommandOnNodes("list", {}, {"node1", "node2"});
    std::cout << distResult << "\n";
    
    // Test Sandbox Execution
    std::cout << "\n=== Testing Sandbox Execution ===\n";
    
    std::string sandboxResult;
    bool sandboxSuccess = extendedCli.ExecuteCommandInSandbox("list", {}, sandboxResult);
    std::cout << "Sandbox execution result: " << sandboxResult << " (Success: " << sandboxSuccess << ")\n";
    
    std::cout << "\n=== All Tests Completed ===\n";
    
    return 0;
}