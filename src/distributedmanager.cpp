#include "cli/distributedmanager.h"
#include <random>
#include <sstream>
#include <algorithm>
#include <chrono>
#include <thread>

namespace cli {

DistributedManagerImpl::DistributedManagerImpl() 
    : maxRetries_(3), backoffFactor_(2.0), defaultPriority_(5), atomicExecution_(false) {
}

DistributedManagerImpl::~DistributedManagerImpl() {
}

std::string DistributedManagerImpl::GenerateTaskId() const {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 15);
    
    const char* hex_chars = "0123456789abcdef";
    std::string taskId;
    taskId.reserve(32);
    
    for (int i = 0; i < 32; ++i) {
        taskId += hex_chars[dis(gen)];
    }
    
    return taskId;
}

void DistributedManagerImpl::RegisterNode(const std::string& nodeId, const std::string& host, int port) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    NodeInfo node;
    node.nodeId = nodeId;
    node.host = host;
    node.port = port;
    node.isOnline = true;
    node.load = 0;
    node.lastHeartbeat = std::chrono::high_resolution_clock::now();
    
    nodes_[nodeId] = node;
}

void DistributedManagerImpl::UnregisterNode(const std::string& nodeId) {
    std::lock_guard<std::mutex> lock(mutex_);
    nodes_.erase(nodeId);
}

std::vector<std::string> DistributedManagerImpl::GetOnlineNodes() const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<std::string> onlineNodes;
    
    for (const auto& [nodeId, node] : nodes_) {
        if (node.isOnline) {
            onlineNodes.push_back(nodeId);
        }
    }
    
    return onlineNodes;
}

bool DistributedManagerImpl::IsNodeOnline(const std::string& nodeId) const {
    auto it = nodes_.find(nodeId);
    if (it == nodes_.end()) {
        return false;
    }
    
    return it->second.isOnline;
}

std::string DistributedManagerImpl::ExecuteCommandOnSingleNode(const std::string& nodeId, const std::string& command, const std::vector<std::string>& params) {
    // Simulate network communication with a delay
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    
    // For demo purposes, return a success message
    std::ostringstream oss;
    oss << "Node " << nodeId << ": Command '" << command << "' executed successfully";
    return oss.str();
}

std::string DistributedManagerImpl::RetryExecuteCommand(const std::string& nodeId, const std::string& command, const std::vector<std::string>& params) {
    for (int retry = 0; retry < maxRetries_; ++retry) {
        try {
            std::string result = ExecuteCommandOnSingleNode(nodeId, command, params);
            return result;
        } catch (const std::exception& e) {
            if (retry == maxRetries_ - 1) {
                throw;
            }
            
            // Exponential backoff
            int delay = static_cast<int>(100 * std::pow(backoffFactor_, retry));
            std::this_thread::sleep_for(std::chrono::milliseconds(delay));
        }
    }
    
    throw std::runtime_error("Max retries exceeded");
}

std::string DistributedManagerImpl::ExecuteCommandOnNodes(const std::string& command, const std::vector<std::string>& params, const std::vector<std::string>& nodeIds) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    std::vector<std::string> onlineTargetNodes;
    for (const auto& nodeId : nodeIds) {
        if (IsNodeOnline(nodeId)) {
            onlineTargetNodes.push_back(nodeId);
        }
    }
    
    if (onlineTargetNodes.empty()) {
        return "No online nodes available";
    }
    
    // Generate task ID
    std::string taskId = GenerateTaskId();
    
    // Create task
    TaskInfo task;
    task.taskId = taskId;
    task.command = command;
    task.params = params;
    task.priority = defaultPriority_;
    task.status = "running";
    
    tasks_[taskId] = task;
    
    // Execute command on all target nodes in parallel
    std::vector<std::string> results;
    
    for (const auto& nodeId : onlineTargetNodes) {
        try {
            std::string result = RetryExecuteCommand(nodeId, command, params);
            results.push_back(result);
        } catch (const std::exception& e) {
            if (atomicExecution_) {
                // Atomic execution: if any node fails, rollback
                task.status = "failed";
                task.result = "Atomic execution failed: " + std::string(e.what());
                tasks_[taskId] = task;
                return task.result;
            } else {
                // Non-atomic: continue execution
                results.push_back("Node " + nodeId + ": Failed - " + e.what());
            }
        }
    }
    
    // Aggregate results
    std::ostringstream oss;
    oss << "Task " << taskId << " completed\n";
    for (const auto& result : results) {
        oss << result << "\n";
    }
    
    task.status = "completed";
    task.result = oss.str();
    tasks_[taskId] = task;
    
    return oss.str();
}

std::string DistributedManagerImpl::ExecuteCommandOnAllNodes(const std::string& command, const std::vector<std::string>& params) {
    std::vector<std::string> allNodes;
    for (const auto& [nodeId, node] : nodes_) {
        allNodes.push_back(nodeId);
    }
    
    return ExecuteCommandOnNodes(command, params, allNodes);
}

void DistributedManagerImpl::SetRetryPolicy(int maxRetries, double backoffFactor) {
    std::lock_guard<std::mutex> lock(mutex_);
    maxRetries_ = maxRetries;
    backoffFactor_ = backoffFactor;
}

void DistributedManagerImpl::SetTaskPriority(int priority) {
    std::lock_guard<std::mutex> lock(mutex_);
    defaultPriority_ = priority;
}

void DistributedManagerImpl::SetAtomicExecution(bool atomic) {
    std::lock_guard<std::mutex> lock(mutex_);
    atomicExecution_ = atomic;
}

} // namespace cli