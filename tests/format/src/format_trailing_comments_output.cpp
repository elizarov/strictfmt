#include <sample//header.h> // include

#pragma once // directive
#define VALUE \
    1 // macro
#define RAW(x) @ x // raw
#define RAW_LINES(x) \
    @ x // first     \
    @ x // last

namespace NStorage {

void Run();

} // namespace NStorage

void Comments() {
    // standalone
    a();      // short
    longer(); // longer
              // continued
    x(); /* block */
    auto url = "http://host"; // literal
#if READY // condition
    Run(); // body
#endif     // end
}

void Wrap() {
    Call(first, secondArgument); // note
}
