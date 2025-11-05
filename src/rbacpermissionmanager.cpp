#include "cli/rbacpermissionmanager.h"
#include <algorithm>

namespace cli {

RBACPermissionManager::RBACPermissionManager() {}

RBACPermissionManager::~RBACPermissionManager() {}

bool RBACPermissionManager::CheckPermission(const std::string& username, const std::string& command, const std::vector<std::string>& params) const {
    // Get user roles
    auto userRolesIt = userRoles_.find(username);
    if (userRolesIt == userRoles_.end()) {
        return false; // No roles assigned, deny by default
    }
    
    // Collect all roles including inherited ones
    std::set<std::string> allRoles;
    for (const auto& role : userRolesIt->second) {
        auto inheritedRoles = GetAllRoles(role);
        allRoles.insert(inheritedRoles.begin(), inheritedRoles.end());
    }
    
    // Check permissions (deny takes precedence)
    bool allowed = false;
    
    for (const auto& role : allRoles) {
        auto rolePermsIt = rolePermissions_.find(role);
        if (rolePermsIt == rolePermissions_.end()) {
            continue;
        }
        
        for (const auto& rule : rolePermsIt->second) {
            // Check command match
            if (rule.command != "*" && rule.command != command) {
                continue;
            }
            
            // Extract resource from params (simplified: assume first param is resource)
            std::string resource;
            if (!params.empty()) {
                resource = params[0];
            }
            
            // Check resource match
            if (MatchResource(rule.resource, resource)) {
                if (!rule.allowed) {
                    return false; // Deny rule takes precedence
                }
                allowed = true; // Mark as allowed, but continue checking for deny rules
            }
        }
    }
    
    return allowed;
}

void RBACPermissionManager::AddPermissionRule(const std::string& role, const std::string& command, const std::string& resource, bool allowed) {
    rolePermissions_[role].emplace_back(command, resource, allowed);
}

void RBACPermissionManager::AssignRole(const std::string& username, const std::string& role) {
    userRoles_[username].insert(role);
}

void RBACPermissionManager::AddRoleInheritance(const std::string& childRole, const std::string& parentRole) {
    roleInheritance_[childRole].insert(parentRole);
}

void RBACPermissionManager::RemovePermissionRule(const std::string& role, const std::string& command, const std::string& resource) {
    auto rolePermsIt = rolePermissions_.find(role);
    if (rolePermsIt == rolePermissions_.end()) {
        return;
    }
    
    auto& rules = rolePermsIt->second;
    rules.erase(
        std::remove_if(rules.begin(), rules.end(),
            [&command, &resource](const PermissionRule& rule) {
                return rule.command == command && rule.resource == resource;
            }),
        rules.end()
    );
}

std::vector<std::string> RBACPermissionManager::GetUserRoles(const std::string& username) const {
    auto userRolesIt = userRoles_.find(username);
    if (userRolesIt == userRoles_.end()) {
        return {};
    }
    return std::vector<std::string>(userRolesIt->second.begin(), userRolesIt->second.end());
}

std::vector<std::string> RBACPermissionManager::GetRolePermissions(const std::string& role) const {
    std::vector<std::string> permissions;
    auto rolePermsIt = rolePermissions_.find(role);
    if (rolePermsIt == rolePermissions_.end()) {
        return permissions;
    }
    
    for (const auto& rule : rolePermsIt->second) {
        permissions.push_back((rule.allowed ? "ALLOW " : "DENY ") + rule.command + " " + rule.resource);
    }
    
    return permissions;
}

std::set<std::string> RBACPermissionManager::GetAllRoles(const std::string& role) const {
    std::set<std::string> roles;
    roles.insert(role);
    
    auto parentRolesIt = roleInheritance_.find(role);
    if (parentRolesIt != roleInheritance_.end()) {
        for (const auto& parentRole : parentRolesIt->second) {
            auto parentRoles = GetAllRoles(parentRole);
            roles.insert(parentRoles.begin(), parentRoles.end());
        }
    }
    
    return roles;
}

bool RBACPermissionManager::MatchResource(const std::string& resourcePattern, const std::string& actualResource) const {
    if (resourcePattern == "*") {
        return true; // Match all resources
    }
    
    if (resourcePattern == actualResource) {
        return true; // Exact match
    }
    
    // Check for wildcard pattern (e.g., "/path/*" matches "/path/file.txt")
    if (resourcePattern.size() > 2 && resourcePattern.substr(resourcePattern.size() - 2) == "/*") {
        std::string prefix = resourcePattern.substr(0, resourcePattern.size() - 2);
        return actualResource == prefix || 
               (actualResource.size() > prefix.size() && 
                actualResource.substr(0, prefix.size() + 1) == prefix + "/");
    }
    
    return false;
}

} // namespace cli