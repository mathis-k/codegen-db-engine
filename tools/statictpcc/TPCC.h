//---------------------------------------------------------------------------
// IMLAB
//---------------------------------------------------------------------------
#ifndef TOOLS_TPCC_H
#define TOOLS_TPCC_H
//---------------------------------------------------------------------------
#include "imlab/Database.h"
#include "imlab/types/Integer.h"
#include "imlab/types/Numeric.h"
#include "imlab/types/Text.h"
#include "imlab/types/Timestamp.h"
#include <array>
//---------------------------------------------------------------------------
namespace statictpcc {
//---------------------------------------------------------------------------
class TPCC {
    public:
    static void LoadCustomer(imlab::Table& db, const std::string& path);

    static void LoadDistrict(imlab::Table& db, const std::string& path);

    static void LoadHistory(imlab::Table& db, const std::string& path);

    static void LoadItem(imlab::Table& db, const std::string& path);

    static void LoadNewOrder(imlab::Table& db, const std::string& path);

    static void LoadOrder(imlab::Table& db, const std::string& path);

    static void LoadOrderLine(imlab::Table& db, const std::string& path);

    static void LoadStock(imlab::Table& db, const std::string& path);

    static void LoadWarehouse(imlab::Table& db, const std::string& path);

    static void LoadTPCC(imlab::Database& db, const std::string& path);
};
//---------------------------------------------------------------------------
} // namespace statictpcc
//---------------------------------------------------------------------------
#endif //TOOLS_TPCC_H
// ---------------------------------------------------------------------------
