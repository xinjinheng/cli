#ifndef CLI_DISTRIBUTEDMANAGER_H
#define CLI_DISTRIBUTEDMANAGER_H

#include "extendedcli.h"
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <mutex>
#include <chrono>

namespace cli {

/**
 * Node information
 */
struct NodeInfo {
    std::string nodeId;
    std::string host;
    int port;
    bool isOnline;
    int load;
    std::chrono::time_point<std::chrono::high_resolution_clock> lastHeartbeat;
    
    NodeInfo() : port(0), isOnline(false), load(0) {}
};

/**
 * Task information
 */
struct TaskInfo {
    std::string taskId;
    std::string command;
    std::vector<std::string> params;
    int priority;
    std::string status;
    std::string result;
    
    TaskInfo() : priority(0) {}
};

/**
 * Distributed Manager for cross-node command execution
 * Supports:
 * - Node discovery and monitoring
 * - Parallel command execution
 * - Failure retry with exponential backoff
 * - Task priority scheduling
 * - Atomic execution (all or nothing)
 */
class DistributedManagerImpl : public DistributedManager {
public:
    DistributedManagerImpl();
    ~DistributedManagerImpl() override;
    
    void RegisterNode(const std::string& nodeId, const std::string& host, int port) override;
    void UnregisterNode(const std::string& nodeId) override;
    std::vector<std::string> GetOnlineNodes() const override;
    std::string ExecuteCommandOnNodes(const std::string& command, const std::vector<std::string>& params, const std::vector<std::string>& nodeIds) override;
    std::string ExecuteCommandOnAllNodes(const std::string& command, const std::vector<std::string>& params) override;
    
    // Additional features
    void SetRetryPolicy(int maxRetries, double backoffFactor);
    void SetTaskPriority(int priority);
    void SetAtomicExecution(bool atomic);
    
private:
    mutable std::mutex mutex_;
    std::unordered_map<std::string, NodeInfo> nodes_;
    std::unordered_map<std::string, TaskInfo> tasks_;
    
    // Configuration
    int maxRetries_;
    double backoffFactor_;
    int defaultPriority_;
    bool atomicExecution_;
    
    std::string GenerateTaskId() const;
    bool IsNodeOnline(const std::string& nodeId) const;
    std::string ExecuteCommandOnSingleNode(const std::string& nodeId, const std::string& command, const std::vector<std::string>& params);
    std::string RetryExecuteCommand(const std::string& nodeId, const std::string& command, const std::vector<std::string>& params);
};

} // namespace cli

#endif // CLI_DISTRIBUTEDMANAGER_H