//---------------------------------------------------------------------------
// IMLAB
//------------------------------------------------------------
#ifndef IMLAB_ALGEBRA_IU_H
#define IMLAB_ALGEBRA_IU_H
//------------------------------------------------------------
#include "imlab/infra/Types.h"
#include <map>
#include <vector>

#include "imlab/Database.h"

//------------------------------------------------------------
namespace imlab::algebra {
    //------------------------------------------------------------
    class IU {
    public:
        /// Column name
        std::string column;
        /// Data type
        Type type;
        /// Index
        int index = -1;
        /// table
        Table* sourceTable = nullptr;

        /// Table IU constructor
        IU(std::string column, Type type) : column(std::move(column)), type(type) {
        }

        IU(std::string column, const Type type, int index, Table* sourceTable) : column(std::move(column)), type(type), index(index), sourceTable(sourceTable) {
        }

        /// Destructor
        ~IU() = default;
    };

    //------------------------------------------------------------
    class Scope {
    public:
        struct IUMap {
            std::string alias;
            const IU *iu;
        };

        /// Constructor
        explicit Scope() = default;

        /// Destructor
        ~Scope() = default;

        /// No copy operations
        Scope(const Scope &) = delete;

        Scope &operator=(const Scope &) = delete;

        /// Move operations
        Scope(Scope &&) = default;

        Scope &operator=(Scope &&) = default;

        std::map<std::string, std::vector<IUMap>> ius;

        void add_table(const std::string &table, const std::string &alias, const std::vector<IU> &table_ius) {
            const std::string effective = alias.empty() ? table : alias;
            for (const auto &iu: table_ius) {
                ius[iu.column].push_back({effective, &iu});
            }
        }

        [[nodiscard]] const IU *resolve(const std::string &table, const std::string &column) const {
            const auto it = ius.find(column);
            if (it == ius.end()) {
                return nullptr;
            }

            const auto &matches = it->second;
            if (!table.empty()) {
                for (const auto &m: matches) {
                    if (m.alias == table) {
                        return m.iu;
                    }
                }
                return nullptr;
            }

            if (matches.size() == 1) {
                return matches.front().iu;
            }
            return nullptr;
        }
    };

    //------------------------------------------------------------
} // namespace imlab::algebra
//------------------------------------------------------------
#endif //IMLAB_ALGEBRA_IU_H
