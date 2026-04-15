#include <cstdint>

class Chip8{
private:
    uint8_t V[16]{};
    uint8_t memory[4096]{};
    uint8_t sp{};
    uint16_t index{};
    uint16_t pc{};
    uint16_t stack[16]{};
    uint8_t delayTimer{};
    uint8_t soundTimer{};
    uint8_t keypad[16]{};
    uint32_t video[64 * 32]{};
    uint16_t opcode;

public:
    bool drawFlag;      //if true then draw
    Chip8();
    bool LoadRom(char const* filename);
    void Cycle();
    uint8_t GetNibble(uint16_t val, int shift, uint16_t mask);
    void SetKeypad(int index, int val);
    int GetDisplay(int i);
    ~Chip8();
};
