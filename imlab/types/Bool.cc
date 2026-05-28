//---------------------------------------------------------------------------
#include "imlab/types/Bool.h"
#include "imlab/infra/Types.h"
#include "imlab/runtime/RuntimeException.h"
#include <limits>
#include <ostream>
//---------------------------------------------------------------------------
using namespace std;

//---------------------------------------------------------------------------
namespace {
    static inline std::string trim_copy(const std::string &s) {
        const auto str_begin = s.find_first_not_of(" \t\n\r\f\v");
        if (str_begin == std::string::npos) return "";
        const auto str_end = s.find_last_not_of(" \t\n\r\f\v");
        return s.substr(str_begin, str_end - str_begin + 1);
    }
} // namespace
//---------------------------------------------------------------------------
namespace imlab {
    //---------------------------------------------------------------------------
    Bool Bool::input(const string &s, const Type &type) {
        if (type.getClass() != Type::kBool) throw RuntimeException("type mismatch");
        std::string t = trim_copy(s);
        std::transform(t.begin(), t.end(), t.begin(), [](unsigned char c) { return std::tolower(c); });

        if (t == "t" || t == "true" || t == "1" || t == "y" || t == "yes") {
            return Bool(true);
        }

        if (t == "f" || t == "false" || t == "0" || t == "n" || t == "no") {
            return Bool(false);
        }

        throw RuntimeException("invalid boolean literal: " + s);
    }

    //---------------------------------------------------------------------------
    void Bool::output(ostream &writer, const Type &type, const Bool &out) {
        if (type.getClass() != Type::kBool) {
            throw RuntimeException("type mismatch");
        }
        writer << (out.value_ ? "true" : "false");
    }

    //---------------------------------------------------------------------------
    Bool Bool::operator&&(const Bool &other) const {
        return Bool(value_ && other.value_);
    }

    //---------------------------------------------------------------------------
    Bool Bool::operator||(const Bool &other) const {
        return Bool(value_ || other.value_);
    }

    //---------------------------------------------------------------------------
    Bool Bool::operator!() const {
        return Bool(!value_);
    }

    bool Bool::operator==(const Bool &o) const {
        return value_ == o.value_;
    }

    //---------------------------------------------------------------------------
} // namespace imlab
//---------------------------------------------------------------------------
