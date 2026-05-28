//---------------------------------------------------------------------------
// IMLAB
//---------------------------------------------------------------------------
#include "tools/statictpcc/TPCC.h"
#include "imlab/Database.h"
#include "imlab/types/Integer.h"
#include "imlab/types/Numeric.h"
#include "imlab/types/Text.h"
#include "imlab/types/Timestamp.h"
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <filesystem>
#include <string_view>
#include <vector>
#include <stdexcept>
#include <tbb/parallel_for.h>
#include <tbb/blocked_range.h>
#include <tbb/enumerable_thread_specific.h>
//---------------------------------------------------------------------------
using namespace imlab;

//---------------------------------------------------------------------------
namespace statictpcc {
    static inline const char *parse_field(const char *ptr, const char *end, std::string_view &out) {
        const char *start = ptr;
        while (ptr < end && *ptr != '|' && *ptr != '\n') {
            ++ptr;
        }
        out = std::string_view(start, ptr - start);
        return ptr < end ? ptr + 1 : ptr;
    }

    static void mmap_loader(Table &table, const std::string &path) {
        const int fd = open(path.c_str(), O_RDONLY);
        if (fd < 0) throw std::runtime_error("Could not open " + path);

        struct stat sb{};
        if (fstat(fd, &sb) < 0) {
            close(fd);
            throw std::runtime_error("Could not stat file " + path);
        }
        if (sb.st_size == 0) {
            close(fd);
            return;
        }

        auto data = static_cast<char *>(mmap(nullptr, sb.st_size, PROT_READ, MAP_PRIVATE, fd, 0));
        if (data == MAP_FAILED) {
            close(fd);
            throw std::runtime_error("mmap failed for " + path);
        }
        madvise(data, sb.st_size, MADV_SEQUENTIAL);

        const char *end = data + sb.st_size;
        const auto &cols = table.schema.columns;

        std::vector<const char *> line_starts;
        line_starts.reserve(sb.st_size / 50);
        line_starts.push_back(data);
        for (const char *p = data; p < end; ++p) {
            if (*p == '\n' && p + 1 < end) {
                line_starts.push_back(p + 1);
            }
        }

        const size_t num_lines = line_starts.size();

        table.rows.resize(num_lines);

        tbb::parallel_for(
            tbb::blocked_range<size_t>(0, num_lines, 512),
            [&](const tbb::blocked_range<size_t> &range) {
                for (size_t i = range.begin(); i < range.end(); ++i) {
                    const char *line_start = line_starts[i];
                    const char *line_end = (i + 1 < num_lines)
                                               ? line_starts[i + 1] - 1
                                               : end;

                    if (line_end <= line_start) continue;

                    auto &row = table.rows[i];
                    row.reserve(cols.size());

                    const char *field_ptr = line_start;

                    for (size_t c = 0; c < cols.size(); ++c) {
                        std::string_view val;
                        if (field_ptr < line_end) {
                            field_ptr = parse_field(field_ptr, line_end, val);
                        }

                        const auto &[colName, type] = cols[c];
                        switch (type.getClass()) {
                            case Type::kInteger:
                                row.emplace_back(Register::from(Integer::input(std::string(val), type)));
                                break;
                            case Type::kNumeric:
                                row.emplace_back(Register::from(Numeric::input(std::string(val), type), type));
                                break;
                            case Type::kText:
                            case Type::kChar:
                            case Type::kVarchar:
                                row.emplace_back(Register::from(Text::input(std::string(val), type), type));
                                break;
                            case Type::kTimestamp:
                                row.emplace_back(Register::from(Timestamp::input(std::string(val), type)));
                                break;
                            case Type::kBool:
                                row.emplace_back(Register::from(Bool::input(std::string(val), type)));
                                break;
                            default:
                                break;
                        }
                    }
                }
            }
        );

        munmap(data, sb.st_size);
        close(fd);
    }

    //---------------------------------------------------------------------------

    void TPCC::LoadWarehouse(Table &table, const std::string &path) {
        mmap_loader(table, path);
    }

    //---------------------------------------------------------------------------
    void TPCC::LoadDistrict(Table &table, const std::string &path) {
        mmap_loader(table, path);
    }

    //---------------------------------------------------------------------------
    void TPCC::LoadCustomer(Table &table, const std::string &path) {
        mmap_loader(table, path);
    }

    //---------------------------------------------------------------------------
    void TPCC::LoadHistory(Table &table, const std::string &path) {
        mmap_loader(table, path);
    }

    //---------------------------------------------------------------------------
    void TPCC::LoadNewOrder(Table &table, const std::string &path) {
        mmap_loader(table, path);
    }

    //---------------------------------------------------------------------------
    void TPCC::LoadOrder(Table &table, const std::string &path) {
        mmap_loader(table, path);
    }

    //---------------------------------------------------------------------------
    void TPCC::LoadOrderLine(Table &table, const std::string &path) {
        mmap_loader(table, path);
    }

    //---------------------------------------------------------------------------
    void TPCC::LoadItem(Table &table, const std::string &path) {
        mmap_loader(table, path);
    }

    //---------------------------------------------------------------------------
    void TPCC::LoadStock(Table &table, const std::string &path) {
        mmap_loader(table, path);
    }

    //---------------------------------------------------------------------------
    void TPCC::LoadTPCC(imlab::Database &db, const std::string &path) {
        namespace fs = std::filesystem;
        if (!fs::exists(path)) {
            throw std::runtime_error("TPCC data path not found: " + path);
        }

        parser::Table warehouseTable;
        warehouseTable.columns = {
            {"w_id", Type::Integer()},
            {"w_name", Type::Varchar(10)},
            {"w_street_1", Type::Varchar(20)},
            {"w_street_2", Type::Varchar(20)},
            {"w_city", Type::Varchar(20)},
            {"w_state", Type::Char(2)},
            {"w_zip", Type::Char(9)},
            {"w_tax", Type::Numeric(4, 4)},
            {"w_ytd", Type::Numeric(12, 2)}
        };
        warehouseTable.id = "warehouse";
        warehouseTable.primary_key = {{"w_id", Type::Integer()}};
        db.createTable(warehouseTable);

        parser::Table districtTable;
        districtTable.columns = {
            {"d_id", Type::Integer()},
            {"d_w_id", Type::Integer()},
            {"d_name", Type::Varchar(10)},
            {"d_street_1", Type::Varchar(20)},
            {"d_street_2", Type::Varchar(20)},
            {"d_city", Type::Varchar(20)},
            {"d_state", Type::Char(2)},
            {"d_zip", Type::Char(9)},
            {"d_tax", Type::Numeric(4, 4)},
            {"d_ytd", Type::Numeric(12, 2)},
            {"d_next_o_id", Type::Integer()}
        };
        districtTable.id = "district";
        districtTable.primary_key = {{"d_w_id", Type::Integer()}, {"d_id", Type::Integer()}};
        db.createTable(districtTable);

        parser::Table customerTable;
        customerTable.columns = {
            {"c_id", Type::Integer()},
            {"c_d_id", Type::Integer()},
            {"c_w_id", Type::Integer()},
            {"c_first", Type::Varchar(16)},
            {"c_middle", Type::Char(2)},
            {"c_last", Type::Varchar(16)},
            {"c_street_1", Type::Varchar(20)},
            {"c_street_2", Type::Varchar(20)},
            {"c_city", Type::Varchar(20)},
            {"c_state", Type::Char(2)},
            {"c_zip", Type::Char(9)},
            {"c_phone", Type::Char(16)},
            {"c_since", Type::Timestamp()},
            {"c_credit", Type::Char(2)},
            {"c_credit_lim", Type::Numeric(12, 2)},
            {"c_discount", Type::Numeric(4, 4)},
            {"c_balance", Type::Numeric(12, 2)},
            {"c_ytd_payment", Type::Numeric(12, 2)},
            {"c_payment_cnt", Type::Integer()},
            {"c_delivery_cnt", Type::Integer()},
            {"c_data", Type::Varchar(500)}
        };
        customerTable.id = "customer";
        customerTable.primary_key = {
            {"c_w_id", Type::Integer()}, {"c_d_id", Type::Integer()}, {"c_id", Type::Integer()}
        };
        db.createTable(customerTable);

        parser::Table historyTable;
        historyTable.columns = {
            {"h_c_id", Type::Integer()},
            {"h_c_d_id", Type::Integer()},
            {"h_c_w_id", Type::Integer()},
            {"h_d_id", Type::Integer()},
            {"h_w_id", Type::Integer()},
            {"h_date", Type::Timestamp()},
            {"h_amount", Type::Numeric(6, 2)},
            {"h_data", Type::Varchar(24)}
        };
        historyTable.id = "history";
        historyTable.primary_key = {};
        db.createTable(historyTable);

        parser::Table newOrderTable;
        newOrderTable.columns = {
            {"no_o_id", Type::Integer()},
            {"no_d_id", Type::Integer()},
            {"no_w_id", Type::Integer()}
        };
        newOrderTable.id = "neworder";
        newOrderTable.primary_key = {
            {"no_w_id", Type::Integer()}, {"no_d_id", Type::Integer()}, {"no_o_id", Type::Integer()}
        };
        db.createTable(newOrderTable);

        parser::Table orderTable;
        orderTable.columns = {
            {"o_id", Type::Integer()},
            {"o_d_id", Type::Integer()},
            {"o_w_id", Type::Integer()},
            {"o_c_id", Type::Integer()},
            {"o_entry_d", Type::Timestamp()},
            {"o_carrier_id", Type::Integer()},
            {"o_ol_cnt", Type::Numeric(2, 0)},
            {"o_all_local", Type::Numeric(1, 0)}
        };
        orderTable.id = "order";
        orderTable.primary_key = {
            {"o_w_id", Type::Integer()}, {"o_d_id", Type::Integer()}, {"o_id", Type::Integer()}
        };
        db.createTable(orderTable);

        parser::Table orderlineTable;
        orderlineTable.columns = {
            {"ol_o_id", Type::Integer()},
            {"ol_d_id", Type::Integer()},
            {"ol_w_id", Type::Integer()},
            {"ol_number", Type::Integer()},
            {"ol_i_id", Type::Integer()},
            {"ol_supply_w_id", Type::Integer()},
            {"ol_delivery_d", Type::Timestamp()},
            {"ol_quantity", Type::Numeric(2, 0)},
            {"ol_amount", Type::Numeric(6, 2)},
            {"ol_dist_info", Type::Char(24)}
        };
        orderlineTable.id = "orderline";
        orderlineTable.primary_key = {
            {"ol_w_id", Type::Integer()}, {"ol_d_id", Type::Integer()}, {"ol_o_id", Type::Integer()},
            {"ol_number", Type::Integer()}
        };
        db.createTable(orderlineTable);

        parser::Table itemTable;
        itemTable.columns = {
            {"i_id", Type::Integer()},
            {"i_im_id", Type::Integer()},
            {"i_name", Type::Varchar(24)},
            {"i_price", Type::Numeric(5, 2)},
            {"i_data", Type::Varchar(50)}
        };
        itemTable.id = "item";
        itemTable.primary_key = {{"i_id", Type::Integer()}};
        db.createTable(itemTable);

        parser::Table stockTable;
        stockTable.columns = {
            {"s_i_id", Type::Integer()},
            {"s_w_id", Type::Integer()},
            {"s_quantity", Type::Numeric(4, 0)},
            {"s_dist_01", Type::Char(24)},
            {"s_dist_02", Type::Char(24)},
            {"s_dist_03", Type::Char(24)},
            {"s_dist_04", Type::Char(24)},
            {"s_dist_05", Type::Char(24)},
            {"s_dist_06", Type::Char(24)},
            {"s_dist_07", Type::Char(24)},
            {"s_dist_08", Type::Char(24)},
            {"s_dist_09", Type::Char(24)},
            {"s_dist_10", Type::Char(24)},
            {"s_ytd", Type::Numeric(8, 0)},
            {"s_order_cnt", Type::Numeric(4, 0)},
            {"s_remote_cnt", Type::Numeric(4, 0)},
            {"s_data", Type::Varchar(50)}
        };
        stockTable.id = "stock";
        stockTable.primary_key = {{"s_w_id", Type::Integer()}, {"s_i_id", Type::Integer()}};
        db.createTable(stockTable);

        tbb::task_group tg;

        tg.run([&]() {
            mmap_loader(db.getTable("warehouse"), path + "/tpcc_warehouse.tbl");
        });
        tg.run([&]() {
            mmap_loader(db.getTable("district"), path + "/tpcc_district.tbl");
        });
        tg.run([&]() {
            mmap_loader(db.getTable("customer"), path + "/tpcc_customer.tbl");
        });
        tg.run([&]() {
            mmap_loader(db.getTable("history"), path + "/tpcc_history.tbl");
        });
        tg.run([&]() {
            mmap_loader(db.getTable("neworder"), path + "/tpcc_neworder.tbl");
        });
        tg.run([&]() {
            mmap_loader(db.getTable("order"), path + "/tpcc_order.tbl");
        });
        tg.run([&]() {
            mmap_loader(db.getTable("orderline"), path + "/tpcc_orderline.tbl");
        });
        tg.run([&]() {
            mmap_loader(db.getTable("item"), path + "/tpcc_item.tbl");
        });
        tg.run([&]() {
            mmap_loader(db.getTable("stock"), path + "/tpcc_stock.tbl");
        });
        tg.wait();

        std::vector<std::pair<std::string, Table *> > table_list;
        for (auto &[name, table]: db.tables) {
            table_list.emplace_back(name, &table);
        }

        tbb::parallel_for(size_t(0), table_list.size(), [&](size_t i) {
            auto &table = *table_list[i].second;
            table.indexMap.reserve(table.rows.size());
            for (size_t j = 0; j < table.rows.size(); ++j) {
                const std::string key = table.buildKey(table.rows[j]);
                if (!key.empty()) {
                    table.indexMap.emplace(key, j);
                }
            }
        });
    }

    //---------------------------------------------------------------------------
} // namespace statictpcc
//---------------------------------------------------------------------------
