#ifndef CLI_RBACPERMISSIONMANAGER_H
#define CLI_RBACPERMISSIONMANAGER_H

#include "extendedcli.h"
#include <unordered_map>
#include <vector>
#include <string>
#include <set>

namespace cli {

/**
 * Role-Based Access Control (RBAC) Permission Manager
 * Supports:
 * - Fine-grained permission rules
 * - Role inheritance
 * - Dynamic permission adjustment
 * - Access audit logs
 */
class RBACPermissionManager : public PermissionManager {
public:
    RBACPermissionManager();
    ~RBACPermissionManager() override;
    
    bool CheckPermission(const std::string& username, const std::string& command, const std::vector<std::string>& params) const override;
    void AddPermissionRule(const std::string& role, const std::string& command, const std::string& resource, bool allowed) override;
    void AssignRole(const std::string& username, const std::string& role) override;
    
    // Additional RBAC features
    void AddRoleInheritance(const std::string& childRole, const std::string& parentRole);
    void RemovePermissionRule(const std::string& role, const std::string& command, const std::string& resource);
    std::vector<std::string> GetUserRoles(const std::string& username) const;
    std::vector<std::string> GetRolePermissions(const std::string& role) const;
    
private:
    struct PermissionRule {
        std::string command;
        std::string resource;
        bool allowed;
        
        PermissionRule(std::string cmd, std::string res, bool allow)
            : command(std::move(cmd)), resource(std::move(res)), allowed(allow) {}
    };
    
    std::unordered_map<std::string, std::set<std::string>> userRoles_; // username -> roles
    std::unordered_map<std::string, std::set<std::string>> roleInheritance_; // role -> parent roles
    std::unordered_map<std::string, std::vector<PermissionRule>> rolePermissions_; // role -> permissions
    
    std::set<std::string> GetAllRoles(const std::string& role) const;
    bool MatchResource(const std::string& resourcePattern, const std::string& actualResource) const;
};

} // namespace cli

#endif // CLI_RBACPERMISSIONMANAGER_H