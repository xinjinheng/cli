#ifndef CLI_BASICNLPPARSER_H
#define CLI_BASICNLPPARSER_H

#include "extendedcli.h"
#include <unordered_map>
#include <vector>
#include <string>
#include <regex>

namespace cli {

/**
 * Basic NLP Parser implementation
 * Supports:
 * - Synonym recognition
 * - Context understanding
 * - Fuzzy matching
 * - Chinese-English mixed input
 */
class BasicNLPParser : public NLPParser {
public:
    BasicNLPParser();
    ~BasicNLPParser() override;
    
    std::string Parse(const std::string& naturalLang) const override;
    void AddSynonym(const std::string& word, const std::string& synonym) override;
    void AddContext(const std::string& context, const std::string& command) override;
    
private:
    std::string Preprocess(const std::string& text) const;
    std::vector<std::string> Tokenize(const std::string& text) const;
    std::string ReplaceSynonyms(const std::string& text) const;
    std::string MatchCommand(const std::vector<std::string>& tokens) const;
    
    std::unordered_map<std::string, std::string> synonyms_;
    std::unordered_map<std::string, std::string> contexts_;
    std::unordered_map<std::string, std::vector<std::string>> commandPatterns_;
    
    // Common command mappings
    void InitializeDefaultMappings();
};

} // namespace cli

#endif // CLI_BASICNLPPARSER_H