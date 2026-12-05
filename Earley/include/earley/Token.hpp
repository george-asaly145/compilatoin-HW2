#pragma once

#include <string>

namespace earley {

// A point in the input text (both 1-based).
struct Position {
    int line = 1;
    int column = 1;
};

// The span of input text a token was read from: `end` is one past its last
// character.
struct Location {
    Position start;
    Position end;
};

// A single input token. Grammar terminals match tokens by `kind` only;
// `value` is carried through into the parse tree/SPPF leaves but is not
// used for matching. `location` is optional bookkeeping for diagnostics
// (left at its default by token streams not produced from text).
struct Token {
    std::string kind;
    std::string value;
    Location location;

    // Compares content only; where the token came from is not part of its
    // identity.
    bool operator==(const Token& other) const {
        return kind == other.kind && value == other.value;
    }
};

} // namespace earley
