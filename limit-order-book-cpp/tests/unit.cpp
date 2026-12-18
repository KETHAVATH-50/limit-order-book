#include "ring.hpp"
#include "book.hpp"
#include <cassert>
#include <cstdlib>
#include <new>
#include <iostream>
using namespace lob;

// Instrument ordinary C++ heap allocations on this single-threaded test path.
static std::size_t allocations = 0;
void* operator new(std::size_t bytes) {
    ++allocations;
    if (void* p = std::malloc(bytes ? bytes : 1)) return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
void* operator new[](std::size_t n) { return ::operator new(n); }
void operator delete[](void* p) noexcept { ::operator delete(p); }
void operator delete[](void* p, std::size_t) noexcept { ::operator delete(p); }

int main() {
    constexpr Side B=Side::Buy, S=Side::Sell;
    constexpr Action L=Action::Limit, C=Action::Cancel, M=Action::Market, A=Action::Amend;
    Ring<int,4> ring;
    int y = 0;
    assert(!ring.pop(y));
    for (int k=0; k<100; ++k) {
        assert(ring.push(3) && ring.push(4) && ring.push(5) && !ring.push(6));
        for (int expected : {3,4,5}) assert(ring.pop(y) && y==expected);
    }
    FlatBook book({20010,2});
    const auto before = allocations;
    assert(book.apply({L,1,B,4095,5}).resting == 5);
    assert(book.apply({L,2,B,4096,3}).resting == 3);
    assert(book.apply({L,3,S,1,1}).error == Error::Full);
    assert(book.apply({A,2,B,0,3}).error == Error::Invalid);
    assert(book.top(B).price == 4096);
    assert(book.apply({A,1,B,65535,2}).resting == 2);
    assert(book.top(B).price == 65535);
    assert(book.apply({C,2}).error == Error::None);
    assert(book.apply({L,3,B,65535,4}).resting == 4);
    assert(book.top(B).qty == 6);
    int count = 0;
    auto r=book.apply({M,4,S,0,10},[&](Fill f){assert(f.maker == (count ? 3u : 1u)); ++count;});
    assert(r.expired == 4 && count == 2 && !book.size());
    assert(book.apply({C,1}).error == Error::Unknown);
    assert(book.apply({L,1,S,1,1}).error == Error::Duplicate);
    assert(book.apply({L,20011,B,50,1}).error == Error::Invalid);
    for (Id i=5; i<20005; ++i) {
        const int p = 1+int((i*4093u)%65535);
        assert(book.apply({L,i,S,p,2}).resting == 2);
        assert(book.top(S).price == p);
        assert(book.apply({C,i}).error == Error::None);
        assert(!book.top(S).price);
    }
    assert(allocations == before);
    std::cout << "Ring wraparound, capacity and node reuse passed. No ordinary new calls on tested flat path.\n";
}
