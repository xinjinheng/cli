#include "cli/tracemanager.h"
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <random>
#include <zlib.h> // For compression

namespace cli {

TraceManagerImpl::TraceManagerImpl() 
    : compressionEnabled_(true), totalTraces_(0), totalExecutionTime_(0) {
}

TraceManagerImpl::~TraceManagerImpl() {
}

std::string TraceManagerImpl::GenerateTraceId() const {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 15);
    
    const char* hex_chars = "0123456789abcdef";
    std::string traceId;
    traceId.reserve(32);
    
    for (int i = 0; i < 32; ++i) {
        traceId += hex_chars[dis(gen)];
    }
    
    return traceId;
}

void TraceManagerImpl::StartTrace(const std::string& command, const std::vector<std::string>& params) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    std::string traceId = GenerateTraceId();
    TraceEntry entry;
    entry.traceId = traceId;
    entry.command = command;
    entry.params = params;
    entry.startTime = std::chrono::high_resolution_clock::now();
    entry.success = false;
    
    traces_[traceId] = entry;
    currentTraceId_ = traceId;
}

void TraceManagerImpl::EndTrace(const std::string& command, bool success, const std::string& result) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (currentTraceId_.empty()) {
        return; // No trace started
    }
    
    auto it = traces_.find(currentTraceId_);
    if (it == traces_.end()) {
        return;
    }
    
    TraceEntry& entry = it->second;
    entry.endTime = std::chrono::high_resolution_clock::now();
    entry.success = success;
    entry.result = result;
    
    // Update statistics
    totalTraces_++;
    auto duration = std::chrono::duration_cast<std::chrono::duration<double>>(entry.endTime - entry.startTime);
    totalExecutionTime_ += duration;
    
    currentTraceId_.clear();
}

std::string TraceManagerImpl::GetTrace(const std::string& traceId) const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto it = traces_.find(traceId);
    if (it == traces_.end()) {
        return "Trace not found";
    }
    
    const TraceEntry& entry = it->second;
    std::ostringstream oss;
    
    oss << "Trace ID: " << entry.traceId << std::endl;
    oss << "Command: " << entry.command << std::endl;
    oss << "Params: ";
    for (const auto& param : entry.params) {
        oss << param << " ";
    }
    oss << std::endl;
    
    auto startTimeMs = std::chrono::time_point_cast<std::chrono::milliseconds>(entry.startTime);
    auto endTimeMs = std::chrono::time_point_cast<std::chrono::milliseconds>(entry.endTime);
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTimeMs - startTimeMs);
    
    oss << "Start Time: " << startTimeMs.time_since_epoch().count() << " ms" << std::endl;
    oss << "End Time: " << endTimeMs.time_since_epoch().count() << " ms" << std::endl;
    oss << "Duration: " << duration.count() << " ms" << std::endl;
    oss << "Success: " << (entry.success ? "Yes" : "No") << std::endl;
    oss << "Result: " << entry.result << std::endl;
    
    return oss.str();
}

std::vector<std::string> TraceManagerImpl::SearchTraces(const std::string& keyword) const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<std::string> results;
    
    for (const auto& [traceId, entry] : traces_) {
        if (entry.command.find(keyword) != std::string::npos || 
            entry.result.find(keyword) != std::string::npos) {
            results.push_back(traceId);
        }
    }
    
    return results;
}

void TraceManagerImpl::AddCustomField(const std::string& key, const std::string& value) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (currentTraceId_.empty()) {
        return;
    }
    
    auto it = traces_.find(currentTraceId_);
    if (it != traces_.end()) {
        it->second.customFields[key] = value;
    }
}

void TraceManagerImpl::SetCompressionEnabled(bool enabled) {
    compressionEnabled_ = enabled;
}

double TraceManagerImpl::GetAverageExecutionTime() const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (totalTraces_ == 0) {
        return 0.0;
    }
    
    return totalExecutionTime_.count() / static_cast<double>(totalTraces_);
}

std::string TraceManagerImpl::CompressTrace(const TraceEntry& entry) const {
    // Simple compression implementation using zlib
    std::ostringstream oss;
    
    // Serialize trace entry
    oss << entry.traceId << ";";
    oss << entry.command << ";";
    for (const auto& param : entry.params) {
        oss << param << ",";
    }
    oss << ";";
    oss << entry.success << ";";
    oss << entry.result;
    
    std::string serialized = oss.str();
    
    // Compress
    uLongf compressedSize = compressBound(serialized.size());
    std::vector<Bytef> compressedData(compressedSize);
    
    int result = compress(compressedData.data(), &compressedSize, 
                         reinterpret_cast<const Bytef*>(serialized.data()), serialized.size());
    
    if (result != Z_OK) {
        return serialized; // Fallback to uncompressed
    }
    
    return std::string(reinterpret_cast<char*>(compressedData.data()), compressedSize);
}

TraceEntry TraceManagerImpl::DecompressTrace(const std::string& compressed) const {
    // Simple decompression implementation using zlib
    uLongf decompressedSize = 1024; // Initial guess
    std::vector<Bytef> decompressedData(decompressedSize);
    
    int result = uncompress(decompressedData.data(), &decompressedSize, 
                           reinterpret_cast<const Bytef*>(compressed.data()), compressed.size());
    
    if (result != Z_OK) {
        // Fallback: assume it's uncompressed
        TraceEntry entry;
        std::istringstream iss(compressed);
        std::string token;
        
        std::getline(iss, entry.traceId, ';');
        std::getline(iss, entry.command, ';');
        
        std::string paramsStr;
        std::getline(iss, paramsStr, ';');
        std::istringstream paramsIss(paramsStr);
        std::string param;
        while (std::getline(paramsIss, param, ',')) {
            if (!param.empty()) {
                entry.params.push_back(param);
            }
        }
        
        std::string successStr;
        std::getline(iss, successStr, ';');
        entry.success = (successStr == "1" || successStr == "true");
        
        std::getline(iss, entry.result);
        
        return entry;
    }
    
    std::string decompressed(reinterpret_cast<char*>(decompressedData.data()), decompressedSize);
    std::istringstream iss(decompressed);
    TraceEntry entry;
    
    std::getline(iss, entry.traceId, ';');
    std::getline(iss, entry.command, ';');
    
    std::string paramsStr;
    std::getline(iss, paramsStr, ';');
    std::istringstream paramsIss(paramsStr);
    std::string param;
    while (std::getline(paramsIss, param, ',')) {
        if (!param.empty()) {
            entry.params.push_back(param);
        }
    }
    
    std::string successStr;
    std::getline(iss, successStr, ';');
    entry.success = (successStr == "1" || successStr == "true");
    
    std::getline(iss, entry.result);
    
    return entry;
}

} // namespace cli