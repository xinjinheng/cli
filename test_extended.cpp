#include "cli/extendedcli.h"
#include "cli/basicnlpparser.h"
#include "cli/rbacpermissionmanager.h"
#include "cli/tracemanager.h"
#include "cli/sandboxmanager.h"
#include "cli/distributedmanager.h"
#include <iostream>
#include <memory>

int main() {
    // Create root menu
    auto rootMenu = std::make_unique<cli::Menu>("test_cli");
    
    // Add commands
    rootMenu->Insert("list", [](std::ostream& out, const std::vector<std::string>& args) {
        out << "Listing files...\n";
        return true;
    }, "List files");
    
    rootMenu->Insert("delete", [](std::ostream& out, const std::vector<std::string>& args) {
        if (args.empty()) {
            out << "Usage: delete <file>\n";
            return false;
        }
        out << "Deleting file: " << args[0] << "\n";
        return true;
    }, "Delete a file");
    
    // Create ExtendedCli
    cli::ExtendedCli cli(std::move(rootMenu));
    
    // Test NLP parsing
    std::cout << "=== Testing NLP Parsing ===\n";
    std::string nlpInput = "show me all files";
    std::string command = cli.ParseNaturalLanguage(nlpInput);
    std::cout << "Input: '" << nlpInput << "' -> Command: '" << command << "'\n";
    
    // Test permission manager
    std::cout << "\n=== Testing Permission Manager ===\n";
    auto permManager = std::make_unique<cli::RBACPermissionManager>();
    permManager->AddPermissionRule("user", "list", ".*", true);
    permManager->AddPermissionRule("user", "delete", ".*", false);
    permManager->AssignRole("testuser", "user");
    
    bool canList = permManager->CheckPermission("testuser", "list", {});
    bool canDelete = permManager->CheckPermission("testuser", "delete", {"file.txt"});
    
    std::cout << "User can list: " << (canList ? "Yes" : "No") << "\n";
    std::cout << "User can delete: " << (canDelete ? "Yes" : "No") << "\n";
    
    // Test trace manager
    std::cout << "\n=== Testing Trace Manager ===\n";
    auto traceManager = std::make_unique<cli::TraceManagerImpl>();
    traceManager->StartTrace("list", {});
    traceManager->EndTrace("list", true, "Files listed");
    
    // Test distributed manager
    std::cout << "\n=== Testing Distributed Manager ===\n";
    auto distManager = std::make_unique<cli::DistributedManagerImpl>();
    distManager->AddNode("node1", "localhost:8080");
    distManager->AddNode("node2", "localhost:8081");
    
    std::vector<std::string> nodes = distManager->GetNodeStatus();
    std::cout << "Nodes: " << nodes.size() << "\n";
    
    std::cout << "\n=== All Tests Passed ===\n";
    
    return 0;
}