#pragma once

#include <vector>
#include <cassert>
#include <cstring>
#include <cstdlib>
#include <variant>
#include <functional>

struct NoneType {};
constexpr NoneType None = {};

template<typename T>
struct Maybe {
    T value;
    bool is_null;

    Maybe(const NoneType&)
        : is_null(true) {}
    Maybe(const T &value)
        : value(value), is_null(false) {}
    
    bool has_value() const { return not is_null; }
    bool is_none() const { return not this->has_value(); }

    T expect(std::function<void()> f) {
        if (this->is_none()) {
            f();
            exit(1);
        }
        return this->value;
    }
};

struct Regex {
private:
    struct RegexAtom {
        enum Kind {
            Wildcard,
            Character,
            Ref,
        } kind;
        
        char ch;
        int  pc;

        ~RegexAtom() {}
        
        static RegexAtom char_atom(char ch) {
            return {
                .kind = RegexAtom::Kind::Character,
                .ch = ch,
            };
        }

        static RegexAtom wildcard_atom() {
            return {
                .kind = RegexAtom::Kind::Wildcard,
            };
        }

        static RegexAtom ref_atom(int pc) {
            return {
                .kind = RegexAtom::Kind::Ref,
                .pc = pc,
            };
        }
    };
    
    struct RegexInstruction {
        enum Kind {
            EatSingle,
            EatZMore,
            EatUnTil,
            TryEatOr,
        } kind;

        struct Teo {
            int savepoint;
            std::vector<
                std::vector<RegexInstruction>> instrs;
        };
        
        std::variant<RegexAtom, Teo> data;

        static RegexInstruction eat_single(RegexAtom atom) {
            return {
                .kind = RegexInstruction::Kind::EatSingle,
                .data = atom,
            };
        }

        static RegexInstruction eat_until(RegexAtom atom) {
            return {
                .kind = RegexInstruction::Kind::EatUnTil,
                .data = atom,
            };
        }
        
        static RegexInstruction eat_zmore(RegexAtom atom) {
            return {
                .kind = RegexInstruction::Kind::EatZMore,
                .data = atom,
            };
        }
    };

    const char *source;
    int         head;
    int         max;

    std::vector<RegexInstruction> instructions;

    void add_inst(RegexInstruction inst) {
        this->instructions.push_back(inst);
    }

    char cur_char() {
        char ch = this->source[this->head];
        return ch;
    }

    char eat_char() {
        char ch = this->cur_char();
        this->head += 1;
        return ch;
    }
    
    Maybe<RegexAtom> parse_atom() {
        char ch = this->cur_char();
        if (ch == '.') {
            this->eat_char();
            return RegexAtom::wildcard_atom();
        } else if (ch == '[') { assert(0 && "TODO"); }
        else if (ch == '(') { assert(0 && "TODO"); }
        else {
            if (ch == '\\') {
                this->eat_char();
                ch = this->cur_char();
                if (ch == '.' || ch == '*' || ch == '[' || ch == '(') {
                    return RegexAtom::char_atom(this->eat_char());
                }
            }

            if (ch == '*') {
                return None;
            }
            
            return RegexAtom::char_atom(this->eat_char());
        }
    }

    bool match_atom(const char *str, int head, RegexAtom atom) {
        if (atom.kind == RegexAtom::Kind::Wildcard) {
            return true;
        }

        if (atom.kind == RegexAtom::Kind::Character) {
            if (atom.ch == str[head]) {
                return true;
            }
            return false;
        }

        assert(0 && "TODO");
    }
    
    bool eat_atom(const char *str, int *head, RegexAtom atom) {
        if (atom.kind == RegexAtom::Kind::Wildcard) {
            (*head)++;
            return true;
        }

        if (atom.kind == RegexAtom::Kind::Character) {
            if (atom.ch == str[*head]) {
                (*head)++;
                return true;
            }
            return false;
        }

        assert(0 && "TODO");
    }
    
public:
    
    static Maybe<Regex> init(const char *str) {
        Regex regex;
        regex.head = 0;
        regex.source = str;
        regex.max = strlen(str);
        regex.instructions = {};
        
        while (regex.head < regex.max) {
            Maybe<RegexAtom> atom_res = regex.parse_atom();
            if (!atom_res.has_value()) {
                char ch = regex.cur_char();
                if (ch == '*') {
                    regex.eat_char();
                    if (regex.instructions.size() == 0) {
                        assert(0 && "TODO");
                    }
                    auto *inst = &regex.instructions[regex.instructions.size() - 1];
                    if (inst->kind == RegexInstruction::Kind::EatSingle) {
                        RegexAtom atom = std::get<RegexAtom>(inst->data);
                        if (atom.kind == RegexAtom::Kind::Character ||
                            atom.kind == RegexAtom::Ref) {
                            *inst = RegexInstruction::eat_zmore(atom);
                        } else {
                            int save_point = regex.head;
                            auto stop_point = regex.parse_atom();
                            if (!stop_point.has_value()) {
                                *inst = RegexInstruction::eat_until(RegexAtom::char_atom('\0'));
                            } else {
                                *inst = RegexInstruction::eat_until(stop_point.value);
                            }
                            regex.head = save_point;
                        }
                    }
                } else assert(0 && "TODO");
            } else {
                regex.add_inst(RegexInstruction::eat_single(atom_res.value));
            }
        }
        
        return regex;
    }

    bool match(const char *subject) {
        int pc = 0;
        int head = 0;
        int max = strlen(subject);
        while (true) {
            if (pc >= this->instructions.size()) {
                break;
            }
            
            if (head >= max && pc < this->instructions.size()) {
                return false;
            }
            
            RegexInstruction inst = this->instructions[pc];
            switch (inst.kind) {
            case RegexInstruction::Kind::EatSingle: {
                RegexAtom atom = std::get<RegexAtom>(inst.data);
                if (this->eat_atom(subject, &head, atom)) {
                } else {
                    if (head >= max && pc >= this->instructions.size())
                        return true;
                    else
                        return false;
                }
            } break;
            case RegexInstruction::Kind::EatZMore: {
                RegexAtom atom = std::get<RegexAtom>(inst.data);
                while (true) {
                    if (this->eat_atom(subject, &head, atom)) {
                        continue;
                    }
                    break;
                }
            } break;
            case RegexInstruction::Kind::EatUnTil: {
                RegexAtom atom = std::get<RegexAtom>(inst.data);
                while (true) {
                    if (this->match_atom(subject, head, atom)) {
                        break;
                    }
                    head += 1;
                }
            } break;
            default:
                assert(0 && "TODO");
                break;
            }
            pc += 1;
        }

        if (head >= max)
            return true;
        else
            return false;
    }
};
