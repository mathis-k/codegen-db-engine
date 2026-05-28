#ifndef IMLAB_REGISTER_H
#define IMLAB_REGISTER_H

#include <variant>
#include <string>
#include <cstdint>
#include <functional>
#include "Types.h"
#include "imlab/types/Bool.h"
#include "imlab/types/Integer.h"
#include "imlab/types/Numeric.h"
#include "imlab/types/Text.h"
#include "imlab/types/Timestamp.h"
//---------------------------------------------------------------------------

namespace imlab {
    class Bool;
    class Integer;
    class Numeric;
    class Text;
    class Timestamp;

    using Value = std::variant<imlab::Bool, imlab::Integer, imlab::Numeric, imlab::Text, imlab::Timestamp>;

    class Register {
    private:
        Type type;
        Value value;

    public:
        Register() = default;
        ~Register() = default;

        Register(Type type, Value value);

        static Register from(const Bool &value);
        static Register from(const Integer &value);
        static Register from(const Numeric &value, const Type &type);
        static Register from(const Text &value, const Type &type);
        static Register from(const Timestamp &value);
        static Register fromString(const Type &type, const std::string &str);

        [[nodiscard]] Type getType() const { return type; }
        [[nodiscard]] const Value &getValue() const { return value; }

        [[nodiscard]] std::string toString() const;
        [[nodiscard]] uint64_t get_hash() const;
        [[nodiscard]] uint64_t hash() const;

        friend bool operator==(const Register &r1, const Register &r2);
        friend bool operator!=(const Register &r1, const Register &r2);
        friend bool operator<(const Register &r1, const Register &r2);
        friend bool operator<=(const Register &r1, const Register &r2);
        friend bool operator>(const Register &r1, const Register &r2);
        friend bool operator>=(const Register &r1, const Register &r2);
    };

    struct RegisterHasher {
        uint64_t operator()(const Register &r) const {
            return r.get_hash();
        }
    };

    struct RegisterVectorHasher {
        uint64_t operator()(const std::vector<Register> &regs) const {
            std::string combined;
            combined.reserve(regs.size() * 8);
            for (const auto &r: regs) {
                uint64_t h = r.get_hash();
                combined.append(reinterpret_cast<const char *>(&h), sizeof(h));
            }
            return std::hash<std::string>{}(combined);
        }
    };
} // namespace imlab

#endif //IMLAB_REGISTER_H
