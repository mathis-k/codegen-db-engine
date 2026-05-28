//---------------------------------------------------------------------------
#include "imlab/types/Text.h"
#include "imlab/infra/Types.h"
#include <algorithm>
#include <cassert>
#include <cinttypes>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <utility>
//---------------------------------------------------------------------------
namespace imlab {
//---------------------------------------------------------------------------
namespace {
//---------------------------------------------------------------------------
inline bool uses_heap(const Text& t) { return t.len > 12; }
//---------------------------------------------------------------------------
inline void free_stored_ptr_if(Text& t) {
    if (!uses_heap(t)) return;
    std::free(t.ptr);
}
//---------------------------------------------------------------------------
inline uint8_t* alloc_and_copy(const void* src, size_t len) {
    uint8_t* ptr = static_cast<uint8_t*>(std::malloc(len));
    if (!ptr) throw std::bad_alloc();
    std::memcpy(ptr, src, len);
    return ptr;
}
//---------------------------------------------------------------------------
inline void copy_contents_from(Text& dst, const Text& src) {
    dst.len = src.len;
    if (!uses_heap(dst)) {
        std::memcpy(dst.data, src.data, sizeof(dst.data));
    } else {
        uint8_t* newptr = alloc_and_copy(src.ptr, dst.len);
        std::memset(dst.data, 0, sizeof(dst.data));
        dst.ptr = newptr;
    }
}
//---------------------------------------------------------------------------
} // namespace
//---------------------------------------------------------------------------
Text::Text() : len(0) {
    std::memset(data, 0, sizeof(data));
}
//---------------------------------------------------------------------------
Text::~Text() {
    free_stored_ptr_if(*this);
}
//---------------------------------------------------------------------------
Text::Text(const Text& other) {
    copy_contents_from(*this, other);
}
//---------------------------------------------------------------------------
Text& Text::operator=(const Text& other) {
    if (this == &other) return *this;
    // free existing heap if any
    free_stored_ptr_if(*this);
    copy_contents_from(*this, other);
    return *this;
}
//---------------------------------------------------------------------------
Text::Text(Text&& other) noexcept : len(other.len) {
    std::memcpy(data, other.data, sizeof(data));
    other.len = 0;
    std::memset(other.data, 0, sizeof(other.data));
}
//---------------------------------------------------------------------------
Text& Text::operator=(Text&& other) noexcept {
    if (this == &other) return *this;
    free_stored_ptr_if(*this);
    len = other.len;
    std::memcpy(data, other.data, sizeof(data));
    other.len = 0;
    std::memset(other.data, 0, sizeof(other.data));
    return *this;
}
//---------------------------------------------------------------------------
uint64_t Text::hash() const {
    if (!uses_heap(*this)) {
        return std::hash<std::string_view>()(std::string_view(reinterpret_cast<const char*>(data) + 4, len));
    } else {
        return std::hash<std::string_view>()(std::string_view(reinterpret_cast<const char*>(ptr), len));
    }
}
//---------------------------------------------------------------------------
Text Text::input(const std::string& in, const Type& type) {
    assert(type.getClass() == Type::kChar || type.getClass() == Type::kVarchar || type.getClass() == Type::kText);

    size_t slen = in.size();
    if (slen > static_cast<size_t>(UINT32_MAX)) {
        throw std::length_error("maximum length exceeded for text type");
    }

    Text t;
    std::memset(t.data, 0, sizeof(t.data));
    t.len = static_cast<uint32_t>(slen);

    if (!uses_heap(t)) {
        std::memcpy(t.data, in.data(), slen);
    } else {
        // store first 4 bytes prefix in data[0..3]
        std::memcpy(&t.data[0], in.data(), 4);
        t.ptr = alloc_and_copy(in.data(), slen);
    }
    return t;
}
//---------------------------------------------------------------------------
void Text::output(std::ostream& os, const Type& type, const Text& out) {
    (void) type;
    assert(type.getClass() == Type::kChar || type.getClass() == Type::kVarchar || type.getClass() == Type::kText);

    if (!uses_heap(out)) {
        os.write(reinterpret_cast<const char*>(out.data), out.len);
    } else {
        os.write(reinterpret_cast<const char*>(out.ptr), out.len);
    }
}
//---------------------------------------------------------------------------
bool Text::operator==(const Text& o) const noexcept {
    if (len != o.len) return false;
    if (!uses_heap(*this)) {
        return std::memcmp(data, o.data, len) == 0;
    } else {
        return std::memcmp(ptr, o.ptr, len) == 0;
    }
}
//---------------------------------------------------------------------------
std::strong_ordering Text::operator<=>(const Text& o) const noexcept {
    size_t minlen = std::min(len, o.len);
    auto aPtr = uses_heap(*this) ? ptr : data;
    auto bPtr = uses_heap(o) ? o.ptr : o.data;
    int cmp = std::memcmp(aPtr, bPtr, minlen);
    if (cmp != 0) return cmp <=> 0;
    return len <=> o.len;
}
//---------------------------------------------------------------------------
} // namespace imlab
//---------------------------------------------------------------------------