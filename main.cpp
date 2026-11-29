#include "utilities/clearScreen.hpp"
#include "utilities/keyboard.hpp"
#include "op_helpers/complexNumbers.hpp"
#include "op_helpers/matrix.hpp"
#include "ui/animations.hpp"
#include "ui/terminal.hpp"
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>
#include <array>
#include <variant>
#include <string_view> ///only "looks" at the string without memorising it
#include <deque>

enum class Op {
    ///real
    ADD,
    SUB,
    MUL,
    DIV,
    MOD,
    POW,
    FACT,
    SQRT,
    LOG, ///with 2 arguments
    LN,
    EXP,
    ABS,
    SIN,
    COS,
    TAN,

    ///bitwise
    AND,
    OR,
    XOR,
    SHL, ///<<
    SHR, ///>>
    NOT,

    ///quantum -> for an angle theta
    RX,
    RY,
    RZ,
    P, ///phase

    ///matrixes
    TENSOR,
    DAG,

    ///unary
    NEG,
    POS,
    COUNT
};

///quantum gates
enum class Gate {
    I, X, Y, Z, S, T, H, CX, CY, CZ, CCX, CCZ, SWAP
};

using Value = std::variant<uint64_t, double, complexNumber<double>, Matrix<complexNumber<double>>>;

enum class Kind {
    INF, PREF, POST, FUNC
};

enum Modes : uint8_t {
    REAL = 1, BITS = 2, QUANT = 4
};

struct OpInfo {
    Op op;
    const char* name;
    Kind kind;
    int32_t prec; ///precedency - only for INF/PREF/POST
    bool rightAssoc;
    int32_t arity; ///1, 2 (for example LOG has 2 arguments)
    uint8_t modes;
};

constexpr OpInfo OPS[] = {
    {Op::ADD, "+", Kind::INF, 10, false, 2, REAL | QUANT},
    {Op::SUB, "-", Kind::INF, 10, false, 2, REAL},
    {Op::MUL, "*", Kind::INF, 20, false, 2, REAL},
    {Op::DIV, "/", Kind::INF, 20, false, 2, REAL},
    {Op::MOD, "%", Kind::INF, 20, false, 2, REAL},
    {Op::POW, "^", Kind::INF, 30, true, 2, REAL},
    {Op::FACT, "!", Kind::POST, 40, false, 1, REAL},
    {Op::SQRT, "sqrt", Kind::FUNC, 0, false, 1, REAL},
    {Op::LOG, "log", Kind::FUNC, 0, false, 2, REAL},
    {Op::LN, "ln", Kind::FUNC, 0, false, 1, REAL},
    {Op::EXP, "exp", Kind::FUNC, 0, false, 1, REAL},
    {Op::ABS, "abs", Kind::FUNC, 0, false, 1, REAL},
    {Op::SIN, "sin", Kind::FUNC, 0, false, 1, REAL},
    {Op::COS, "cos", Kind::FUNC, 0, false, 1, REAL},
    {Op::TAN, "tan", Kind::FUNC, 0, false, 1, REAL},
    {Op::AND, "&", Kind::INF, 30, false, 2, BITS},
    {Op::OR, "|", Kind::INF, 10, false, 2, BITS},
    {Op::XOR, "^", Kind::INF, 20, false, 2, BITS},
    {Op::SHL, "<<", Kind::INF, 40, false, 2, BITS},
    {Op::SHR, ">>", Kind::INF, 40, false, 2, BITS},
    {Op::NOT, "~", Kind::PREF, 50, true, 1, BITS},
    {Op::RX, "RX", Kind::FUNC, 0, false, 1, QUANT},
    {Op::RY, "RY", Kind::FUNC, 0, false, 1, QUANT},
    {Op::RZ, "RZ", Kind::FUNC, 0, false, 1, QUANT},
    {Op::P, "P", Kind::FUNC, 0, false, 1, QUANT},
    {Op::TENSOR, "tensor", Kind::FUNC, 0, false, 2, QUANT},
    {Op::DAG, "'", Kind::POST, 40, false, 1, QUANT},
    {Op::NEG, "-", Kind::PREF, 25, true, 1, REAL},
    {Op::POS, "+", Kind::PREF, 25, true, 1, REAL}
};

constexpr bool opsInOrder() {
    for (size_t i = 0; i < std::size(OPS); ++i) {
        if (static_cast<size_t>(OPS[i].op) != i) {
            return false;
        }
    }

    return true;
}

///assert to verify if the table is syncronised with the enum class or not
static_assert(std::size(OPS) == static_cast<size_t>(Op::COUNT), "OPS is not syncronized with Op");
static_assert(opsInOrder(), "OPS order != Op order");

inline const OpInfo* info(Op o) {
    return &OPS[static_cast<size_t>(o)];
}

struct Node {
    const OpInfo *op = nullptr;
    Value v;
    Node *l = nullptr, *r = nullptr;
};

using NodeArena = std::deque<Node>;

Node* make(NodeArena& arena) {
    return &arena.emplace_back();
}

struct TreeBuilder {
    Node *root = nullptr;
    std::vector<Node*> spine; ///right chain

    void addOperand(Node* x) {
        if (spine.empty()) {
            root = x;
        } else {
            spine.back()->r = x;
        }
    }

    void addInf(Node* x) {
        while (!spine.empty() && (spine.back()->op->prec > x->op->prec || (spine.back()->op->prec == x->op->prec && !x->op->rightAssoc))) {
            spine.pop_back();
        }

        if (spine.empty()) {
            x->l = root;
            root = x;
        } else {
            x->l = spine.back()->r;
            spine.back()->r = x;
        }

        spine.push_back(x);
    }

    void addPref(Node* x) {
        addOperand(x);
        spine.push_back(x);
    }

    void addPost(Node* x) {
        Node*& slot = spine.empty() ? root : spine.back()->r;
        x->l = slot;
        slot = x;
    }
};

void runMode(uint8_t mode) {
    std::string s;
    ///placeholder
}

bool are_you_sure() {
    int8_t selected = 0;

    while (true) {
        drawFrame(std::string("Do you want to exit this app?\n\n") + (!selected ? "  > No\n    Yes\n" : "    No\n  > Yes\n"));

        switch (Keyboard::readKey()) {
            case Keyboard::Key::UP:
            case Keyboard::Key::DOWN:
                selected ^= 1;
                break;
             case Keyboard::Key::ENTER:
                return selected;
            case Keyboard::Key::ESC:
                return false;
            default:
                break;
        }
    }
}

uint8_t menu() {
    Keyboard::RawMode raw;
    AltScreen screen;
    int8_t selected;

    for (uint32_t tick = 0;; ++tick) {
        drawFrame(titleFrame(tick) + menuFrame(selected, tick) + "\n\nNavigation guide:\n[placeholder]");

        switch (Keyboard::readKey(33)) { ///~30fps
            case Keyboard::Key::UP:
                selected = (selected + 2) % 3;
                break;
            case Keyboard::Key::DOWN:
                selected = (selected + 1) % 3;
                break;
            case Keyboard::Key::ENTER:
                return static_cast<uint8_t>(1 << selected);
            case Keyboard::Key::NUM_1:
                return REAL;
            case Keyboard::Key::NUM_2:
                return BITS;
            case Keyboard::Key::NUM_3:
                return QUANT;
            case Keyboard::Key::ESC:
                if (are_you_sure()) {
                    return 0;
                }

                break;
            default:
                break;
        }
    }
}

int main() {
    enableANSI();
    for (uint8_t mode = menu(); mode; mode = menu()) {
        runMode(mode);
    }
}