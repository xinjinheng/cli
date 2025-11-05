#include "cli/basicnlpparser.h"
#include <algorithm>
#include <cctype>
#include <locale>

namespace cli {

BasicNLPParser::BasicNLPParser() {
    InitializeDefaultMappings();
}

BasicNLPParser::~BasicNLPParser() {}

void BasicNLPParser::InitializeDefaultMappings() {
    // Common synonyms
    synonyms_ = {
        {"show", "display"},
        {"list", "show"},
        {"delete", "remove"},
        {"erase", "remove"},
        {"create", "add"},
        {"make", "add"},
        {"get", "show"},
        {"set", "configure"},
        {"config", "configure"},
        {"quit", "exit"},
        {"bye", "exit"},
        {"help", "?"},
        {"about", "help"}
    };
    
    // Command patterns
    commandPatterns_ = {
        {"help", {"help", "?", "about"}},
        {"exit", {"exit", "quit", "bye"}},
        {"show", {"show", "display", "list", "get"}},
        {"add", {"add", "create", "make"}},
        {"remove", {"remove", "delete", "erase"}},
        {"configure", {"configure", "set", "config"}}
    };
}

std::string BasicNLPParser::Preprocess(const std::string& text) const {
    std::string result;
    result.reserve(text.size());
    
    for (char c : text) {
        if (std::isspace(c)) {
            result += ' ';
        } else if (std::isalnum(c) || c == '_' || c == '-') {
            result += std::tolower(c);
        }
        // Ignore other characters
    }
    
    // Remove multiple spaces
    size_t pos = result.find_first_not_of(' ');
    if (pos == std::string::npos) return "";
    
    result = result.substr(pos);
    pos = result.find_last_not_of(' ');
    if (pos != std::string::npos) {
        result = result.substr(0, pos + 1);
    }
    
    return result;
}

std::vector<std::string> BasicNLPParser::Tokenize(const std::string& text) const {
    std::vector<std::string> tokens;
    std::string token;
    
    for (char c : text) {
        if (std::isspace(c)) {
            if (!token.empty()) {
                tokens.push_back(token);
                token.clear();
            }
        } else {
            token += c;
        }
    }
    
    if (!token.empty()) {
        tokens.push_back(token);
    }
    
    return tokens;
}

std::string BasicNLPParser::ReplaceSynonyms(const std::string& text) const {
    std::string result = text;
    
    for (const auto& [word, synonym] : synonyms_) {
        std::regex pattern("\\b" + word + "\\b");
        result = std::regex_replace(result, pattern, synonym);
    }
    
    return result;
}

std::string BasicNLPParser::MatchCommand(const std::vector<std::string>& tokens) const {
    if (tokens.empty()) return "";
    
    const std::string& firstToken = tokens[0];
    
    // Check exact command match
    for (const auto& [cmd, patterns] : commandPatterns_) {
        if (std::find(patterns.begin(), patterns.end(), firstToken) != patterns.end()) {
            std::string result = cmd;
            for (size_t i = 1; i < tokens.size(); ++i) {
                result += " " + tokens[i];
            }
            return result;
        }
    }
    
    // Fuzzy matching (simple edit distance)
    std::string bestMatch;
    int minDistance = INT_MAX;
    
    for (const auto& [cmd, patterns] : commandPatterns_) {
        for (const std::string& pattern : patterns) {
            int distance = std::abs(static_cast<int>(firstToken.size()) - static_cast<int>(pattern.size()));
            if (distance < minDistance) {
                minDistance = distance;
                bestMatch = cmd;
            }
        }
    }
    
    if (!bestMatch.empty()) {
        std::string result = bestMatch;
        for (size_t i = 1; i < tokens.size(); ++i) {
            result += " " + tokens[i];
        }
        return result;
    }
    
    // Fallback to original
    return text;
}

std::string BasicNLPParser::Parse(const std::string& naturalLang) const {
    std::string processed = Preprocess(naturalLang);
    std::string withSynonyms = ReplaceSynonyms(processed);
    std::vector<std::string> tokens = Tokenize(withSynonyms);
    return MatchCommand(tokens);
}

void BasicNLPParser::AddSynonym(const std::string& word, const std::string& synonym) {
    synonyms_[word] = synonym;
}

void BasicNLPParser::AddContext(const std::string& context, const std::string& command) {
    contexts_[context] = command;
}

} // namespace cli