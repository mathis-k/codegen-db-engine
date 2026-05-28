//---------------------------------------------------------------------------
#ifndef IMLAB_TEXT_H
#define IMLAB_TEXT_H
//---------------------------------------------------------------------------
#include <cstdint>
#include <ostream>
#include <string>
//---------------------------------------------------------------------------
namespace imlab {
//---------------------------------------------------------------------------
class Type;
//---------------------------------------------------------------------------
class __attribute__((packed)) Text {
    public:
    // German string layout
    uint32_t len;
    union {
        // if len  > 12, data contains a pointer to the heap allocation
        // data[0..3] contains the first 4 bytes of the string (prefix)
        // data[4..11] contains the pointer (8 bytes)
        // if len <= 12, data contains the complete string
        struct __attribute__((packed)) {
            uint8_t prefix[4];
            uint8_t* ptr;
        };
        uint8_t data[12];
    };

    /// Constructor
    Text();
    /// Destructor
    ~Text();
    /// Copy constructor
    Text(const Text& other);
    /// Copy assignment
    Text& operator=(const Text& other);
    /// Move constructor
    Text(Text&& other) noexcept;
    /// Move assignment
    Text& operator=(Text&& other) noexcept;

    /// Hash function
    uint64_t hash() const;

    /// Input function
    static Text input(const std::string& in, const Type& type);
    /// Output function
    static void output(std::ostream& os, const Type& type, const Text& t);

    /// Comparison functions
    bool operator==(const Text& o) const noexcept;
    std::strong_ordering operator<=>(const Text& o) const noexcept;
};
//---------------------------------------------------------------------------
static_assert(sizeof(Text) == 16);
//---------------------------------------------------------------------------
} // namespace imlab
//---------------------------------------------------------------------------
template <>
struct std::hash<imlab::Text> {
    size_t operator()(const imlab::Text& t) const noexcept { return t.hash(); }
};
//---------------------------------------------------------------------------
#endif //IMLAB_TEXT_H
//---------------------------------------------------------------------------