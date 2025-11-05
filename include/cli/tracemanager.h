#ifndef CLI_TRACEMANAGER_H
#define CLI_TRACEMANAGER_H

#include "extendedcli.h"
#include <unordered_map>
#include <vector>
#include <string>
#include <chrono>
#include <memory>
#include <mutex>

namespace cli {

/**
 * Trace entry for command execution
 */
struct TraceEntry {
    std::string traceId;
    std::string command;
    std::vector<std::string> params;
    std::chrono::time_point<std::chrono::high_resolution_clock> startTime;
    std::chrono::time_point<std::chrono::high_resolution_clock> endTime;
    bool success;
    std::string result;
    std::unordered_map<std::string, std::string> customFields;
    
    TraceEntry() : success(false) {}
};

/**
 * Trace Manager for command execution tracking
 * Supports:
 * - Full execution trace logging
 * - Compressed storage
 * - Efficient search
 * - Custom trace dimensions
 */
class TraceManagerImpl : public TraceManager {
public:
    TraceManagerImpl();
    ~TraceManagerImpl() override;
    
    void StartTrace(const std::string& command, const std::vector<std::string>& params) override;
    void EndTrace(const std::string& command, bool success, const std::string& result = "") override;
    std::string GetTrace(const std::string& traceId) const override;
    std::vector<std::string> SearchTraces(const std::string& keyword) const override;
    
    // Additional features
    void AddCustomField(const std::string& key, const std::string& value);
    void SetCompressionEnabled(bool enabled);
    double GetAverageExecutionTime() const;
    
private:
    mutable std::mutex mutex_;
    std::unordered_map<std::string, TraceEntry> traces_;
    std::string currentTraceId_;
    bool compressionEnabled_;
    size_t totalTraces_;
    std::chrono::duration<double> totalExecutionTime_;
    
    std::string GenerateTraceId() const;
    std::string CompressTrace(const TraceEntry& entry) const;
    TraceEntry DecompressTrace(const std::string& compressed) const;
};

} // namespace cli

#endif // CLI_TRACEMANAGER_H