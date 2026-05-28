//---------------------------------------------------------------------------
#include "imlab/infra/Register.h"
#include "imlab/types/Bool.h"
#include "imlab/types/Integer.h"
#include "imlab/types/Numeric.h"
#include "imlab/types/Text.h"
#include "imlab/types/Timestamp.h"
#include <sstream>
#include <stdexcept>

//---------------------------------------------------------------------------
namespace imlab {
    //---------------------------------------------------------------------------
    Register::Register(Type type, Value value)
        : type(type), value(std::move(value)) {
    }

    Register Register::from(const Bool &value) {
        return {Type::Bool(), value};
    }

    Register Register::from(const Integer &value) {
        return {Type::Integer(), value};
    }

    Register Register::from(const Numeric &value, const Type &type) {
        return {type, value};
    }

    Register Register::from(const Text &value, const Type &type) {
        return {type, value};
    }

    Register Register::from(const Timestamp &value) {
        return {Type::Timestamp(), value};
    }

    Register Register::fromString(const Type &type, const std::string &str) {
        switch (type.getClass()) {
            case Type::kBool:
                return Register::from(imlab::Bool::input(str, type));
            case Type::kInteger:
                return Register::from(imlab::Integer::input(str, type));
            case Type::kNumeric:
                return Register::from(imlab::Numeric::input(str, type), type);
            case Type::kText:
                return Register::from(imlab::Text::input(str, type), type);
            case Type::kTimestamp:
                return Register::from(imlab::Timestamp::input(str, type));
            default:
                throw std::runtime_error("Unknown type in Register::fromString");
        }
    }

    std::string Register::toString() const {
        std::ostringstream ss;
        std::visit([&]<typename T0>(const T0 &val) {
            using T = std::decay_t<T0>;
            T::output(ss, type, val);
        }, value);
        return ss.str();
    }

    uint64_t Register::get_hash() const {
        return std::visit([&](const auto &val) {
            return val.hash();
        }, value);
    }

    uint64_t Register::hash() const {
        return std::visit([&](const auto &val) {
            return val.hash();
        }, value);
    }

    bool operator==(const Register &r1, const Register &r2) {
        if (r1.type != r2.type) {
            return false;
        }
        return std::visit([]<typename T0, typename T1>(const T0 &a, const T1 &b) -> bool {
            using A = std::decay_t<T0>;
            using B = std::decay_t<T1>;
            if constexpr (std::is_same_v<A, B>) {
                return a == b;
            } else {
                return false;
            }
        }, r1.value, r2.value);
    }

    bool operator!=(const Register &r1, const Register &r2) {
        return !(r1 == r2);
    }

    bool operator<(const Register &r1, const Register &r2) {
        if (r1.type != r2.type) {
            throw std::runtime_error("Cannot compare registers of different types");
        }
        return std::visit([]<typename T0, typename T1>(const T0 &a, const T1 &b) -> bool {
            using A = std::decay_t<T0>;
            using B = std::decay_t<T1>;
            if constexpr (std::is_same_v<A, B>) {
                return a < b;
            } else {
                throw std::runtime_error("Mismatched Register types in operator<");
            }
        }, r1.value, r2.value);
    }

    bool operator<=(const Register &r1, const Register &r2) {
        return (r1 < r2) || (r1 == r2);
    }

    bool operator>(const Register &r1, const Register &r2) {
        return !(r1 <= r2);
    }

    bool operator>=(const Register &r1, const Register &r2) {
        return !(r1 < r2);
    }
} // namespace imlab
//---------------------------------------------------------------------------
