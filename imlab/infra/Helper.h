//---------------------------------------------------------------------------
#ifndef IMLAB_INFRA_HELPER_H
#define IMLAB_INFRA_HELPER_H
//---------------------------------------------------------------------------
#include "imlab/runtime/RuntimeException.h"
#include <algorithm>
#include <cassert>
#include <regex>
#include "imlab/infra/SourceCodeLocation.h"
#include <string>
#include <unordered_map>

//---------------------------------------------------------------------------
namespace imlab::helper {
    //---------------------------------------------------------------------------
    static inline std::string makeSourceCodeLocation(imlab::SourceLocation loc = SourceLocation()) {
        return loc.toString();
    }

    //---------------------------------------------------------------------------
    static inline void tolower(std::string &text) {
        std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
    }

    //---------------------------------------------------------------------------
    static inline std::string removeAdditionalWhitespaces(std::string &text) {
        auto value = std::regex_replace(text, std::regex("^ +| +$|( ) +"), "$1");
        return std::regex_replace(value, std::regex(" +"), " ");
    }

    //---------------------------------------------------------------------------
    static inline uint32_t trimmed_len(const uint8_t* data, uint32_t len) {
        while (len > 0 && data[len - 1] == ' ') {
            len--;
        }
        return len;
    }


    //---------------------------------------------------------------------------
    [[noreturn]] static inline void notYetImplemented() {
        throw imlab::RuntimeException("not yet implemented");
    }

    //---------------------------------------------------------------------------
    static inline std::string doubleToString(double value) {
        std::string str = std::to_string(value);
        str.erase(str.find_last_not_of('0') + 1, std::string::npos);
        if (str.back() == '.') {
            str.pop_back();
        }
        return str;
    }

    //---------------------------------------------------------------------------
    struct NameGeneratorState {
        std::unordered_map<std::string, unsigned> counters;
        std::string prefix;

        void reset() {
            counters.clear();
        }
    };

    inline thread_local NameGeneratorState *current_state = nullptr;
    inline thread_local NameGeneratorState default_state;

    class NameGeneratorContext {
    private:
        NameGeneratorState state_;
        NameGeneratorState *previous_state_;

    public:
        explicit NameGeneratorContext(std::string prefix = "")
            : previous_state_(current_state) {
            state_.prefix = std::move(prefix);
            current_state = &state_;
        }

        ~NameGeneratorContext() {
            current_state = previous_state_;
        }

        NameGeneratorContext(const NameGeneratorContext &) = delete;

        NameGeneratorContext &operator=(const NameGeneratorContext &) = delete;
    };

    inline std::string getUniqueName(const std::string &base) {
        auto *state = current_state ? current_state : &default_state;
        return state->prefix + base + "_" + std::to_string(state->counters[base]++);
    }
} // namespace helper
//---------------------------------------------------------------------------
#endif //IMLAB_INFRA_HELPER_H
//---------------------------------------------------------------------------
