#include "cli/sandboxmanager.h"
#include <iostream>
#include <sstream>
#include <fstream>
#include <cstdlib>
#include <stdexcept>

#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#endif

namespace cli {

SandboxManagerImpl::SandboxManagerImpl() {
#ifdef _WIN32
    jobHandle_ = NULL;
#endif
}

SandboxManagerImpl::~SandboxManagerImpl() {
    CleanupSandbox();
}

void SandboxManagerImpl::StartSandbox(const SandboxConfig& config) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    // Cleanup any existing sandbox
    CleanupSandbox();
    
    // Set current configuration
    currentConfig_ = config;
    
#ifdef _WIN32
    // Create a job object for resource management
    jobHandle_ = CreateJobObject(NULL, NULL);
    if (jobHandle_ == NULL) {
        throw std::runtime_error("Failed to create job object");
    }
#endif
    
    // Apply resource limits
    ApplyResourceLimits();
}

void SandboxManagerImpl::ApplyResourceLimits() {
    std::lock_guard<std::mutex> lock(mutex_);
    
#ifdef _WIN32
    ApplyWindowsResourceLimits();
#else
    ApplyLinuxResourceLimits();
#endif
}

bool SandboxManagerImpl::ApplyWindowsResourceLimits() {
#ifdef _WIN32
    if (jobHandle_ == NULL) {
        return false;
    }
    
    // Set memory limit
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION jobInfo = {0};
    jobInfo.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_PROCESS_MEMORY;
    jobInfo.ProcessMemoryLimit = currentConfig_.memoryLimitMB * 1024 * 1024;
    
    if (!SetInformationJobObject(jobHandle_, JobObjectExtendedLimitInformation, &jobInfo, sizeof(jobInfo))) {
        return false;
    }
    
    // Set CPU limit
    JOBOBJECT_CPU_RATE_CONTROL_INFORMATION cpuInfo = {0};
    cpuInfo.ControlFlags = JOB_OBJECT_CPU_RATE_CONTROL_ENABLE | JOB_OBJECT_CPU_RATE_CONTROL_HARD_CAP;
    cpuInfo.CpuRate = currentConfig_.cpuUsageLimit * 100;
    
    if (!SetInformationJobObject(jobHandle_, JobObjectCpuRateControlInformation, &cpuInfo, sizeof(cpuInfo))) {
        return false;
    }
    
    return true;
#else
    return false;
#endif
}

bool SandboxManagerImpl::ApplyLinuxResourceLimits() {
    // Not implemented for Linux yet
    return false;
}

bool SandboxManagerImpl::ExecuteInSandbox(const std::string& command, const std::vector<std::string>& params, std::string& result) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    // Check if command is allowed
    if (!IsCommandAllowed(command)) {
        result = "Command not allowed in sandbox: " + command;
        return false;
    }
    
    // Build full command string
    std::ostringstream oss;
    oss << command;
    for (const auto& param : params) {
        oss << " " << param;
    }
    
    std::string fullCommand = oss.str();
    
#ifdef _WIN32
    if (jobHandle_ != NULL) {
        // Execute command in Windows job object
        STARTUPINFO si = {0};
        PROCESS_INFORMATION pi = {0};
        si.cb = sizeof(si);
        
        // Create process suspended
        if (!CreateProcess(NULL, const_cast<char*>(fullCommand.c_str()), NULL, NULL, FALSE, 
                          CREATE_SUSPENDED | CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi)) {
            result = "Failed to create process: " + std::to_string(GetLastError());
            return false;
        }
        
        // Assign process to job object
        if (!AssignProcessToJobObject(jobHandle_, pi.hProcess)) {
            TerminateProcess(pi.hProcess, 0);
            CloseHandle(pi.hProcess);
            CloseHandle(pi.hThread);
            result = "Failed to assign process to job object: " + std::to_string(GetLastError());
            return false;
        }
        
        // Resume process
        ResumeThread(pi.hThread);
        
        // Wait for process to finish
        WaitForSingleObject(pi.hProcess, INFINITE);
        
        // Get exit code
        DWORD exitCode;
        GetExitCodeProcess(pi.hProcess, &exitCode);
        
        // Cleanup
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
        
        result = "Command executed with exit code: " + std::to_string(exitCode);
        return exitCode == 0;
    }
#endif
    
    // Fallback to standard system call if sandbox not available
    FILE* pipe = _popen(fullCommand.c_str(), "r");
    if (!pipe) {
        result = "Failed to execute command";
        return false;
    }
    
    char buffer[128];
    std::ostringstream output;
    while (fgets(buffer, sizeof(buffer), pipe) != NULL) {
        output << buffer;
    }
    
    int status = _pclose(pipe);
    result = output.str();
    
    return status == 0;
}

void SandboxManagerImpl::CleanupSandbox() {
    std::lock_guard<std::mutex> lock(mutex_);
    
#ifdef _WIN32
    if (jobHandle_ != NULL) {
        CloseHandle(jobHandle_);
        jobHandle_ = NULL;
    }
#endif
    
    // Reset current configuration
    currentConfig_ = SandboxConfig();
}

void SandboxManagerImpl::SetDefaultConfig(const SandboxConfig& config) {
    std::lock_guard<std::mutex> lock(mutex_);
    defaultConfig_ = config;
}

SandboxConfig SandboxManagerImpl::GetDefaultConfig() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return defaultConfig_;
}

bool SandboxManagerImpl::IsCommandAllowed(const std::string& command) const {
    if (currentConfig_.allowedCommands.empty()) {
        return true; // Allow all commands if no restriction
    }
    
    // Check if command is in allowed list
    return currentConfig_.allowedCommands.find(command) != currentConfig_.allowedCommands.end();
}

bool SandboxManagerImpl::IsPathAllowed(const std::string& path) const {
    if (currentConfig_.allowedDirectories.empty()) {
        return true; // Allow all paths if no restriction
    }
    
    // Check if path is in allowed directories
    for (const auto& allowedDir : currentConfig_.allowedDirectories) {
        if (path.find(allowedDir) == 0) {
            return true;
        }
    }
    
    return false;
}

} // namespace cli