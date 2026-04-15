#include <cstring>
#include <fstream>
#include <iostream>
#include "chip8.h"

const unsigned int START_ADDRESS = 0x200;
const unsigned int FONTSETSIZE = 80;
const unsigned int FONTSET_ADDRESS = 0x50;

Chip8::Chip8(){
    uint8_t fontset[FONTSETSIZE] = {
        0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
        0x20, 0x60, 0x20, 0x20, 0x70, // 1
        0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
        0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
        0x90, 0x90, 0xF0, 0x10, 0x10, // 4
        0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
        0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
        0xF0, 0x10, 0x20, 0x40, 0x40, // 7
        0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
        0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
        0xF0, 0x90, 0xF0, 0x90, 0x90, // A
        0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
        0xF0, 0x80, 0x80, 0x80, 0xF0, // C
        0xE0, 0x90, 0x90, 0x90, 0xE0, // D
        0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
        0xF0, 0x80, 0xF0, 0x80, 0x80  // F
    };

    pc = 0x200;      //rom instructions starts at 0x200

    //reset register
    index = 0;
    sp = 0;
    soundTimer = 0;
    delayTimer = 0;

    //reset memory, register and stack
    memset(V, 0, sizeof(V));
    memset(stack, 0, sizeof(stack));
    memset(memory, 0, sizeof(memory));

    drawFlag = false;

    //load fontset into memory
    for(unsigned int i = 0; i < FONTSETSIZE; i++){
        memory[FONTSET_ADDRESS + i] = fontset[i];
    }

    //reset display and keypad
    memset(video, 0, sizeof(video));
    memset(keypad, 0, sizeof(keypad));

    //seed rng
    srand(time(NULL));
}

bool Chip8::LoadRom(char const* filename){
    std::ifstream file(filename, std::ios::binary | std::ios::ate);     //reads data in binary mode

    if(file.is_open()){
        //get size of file and allocate buffer
        std::streampos size = file.tellg();

        //if ROM larger than available memory
        if(size > (4096 - START_ADDRESS)){
            file.close();
            return false;
        }

        char* buffer = new char[size];

        //seek to beginning and read into buffer
        file.seekg(0, std::ios_base::beg);
        file.read(buffer, size);
        file.close();

        //load rom into memory
        for(long i = 0; i < size; ++i){
            memory[START_ADDRESS + i] = buffer[i];
        }

        delete[] buffer;
        return true;
    }
    return false;
}

uint8_t Chip8::GetNibble(uint16_t val, int shift, uint16_t mask = 0xFFFF){
    return ((val & mask) >> shift);
}

void Chip8::SetKeypad(int index, int val){
    keypad[index] = val;
}

int Chip8::GetDisplay(int i){
    return video[i];
}

 void Chip8::Cycle(){
    opcode = (memory[pc] << 8 | memory[pc + 1]);   //fetch opcode of 2bytes
    const uint8_t msb = GetNibble(opcode, 12, 0xF000);
    uint8_t value, reg, reg1;

    switch(msb){
        case 0:
            // only 00E0 and 00EE instruction
            switch(opcode){
                // CLS -> clear screen
                case 0x00E0:
                    memset(video, 0, sizeof(video));
                    drawFlag = true;
                    pc += 2;
                    break;

                // RET -> return subroutine
                case 0x00EE:
                    sp--;
                    pc = stack[sp];
                    pc += 2;
                    break;

                default:
                    std::cerr << "Unknown instruction - " << opcode;
                    break;
            }
            break;

        case 1:
            //1NNN -> Jump to NNN
            pc = opcode & 0x0FFF;
            break;

        case 2:
            //2NNN -> call subroutine at NNN
            //store address in stack and move pc to NNN
            stack[sp] = pc;
            sp++;
            pc = opcode & 0x0FFF;
            break;

        case 3:
            //3xkk -> skip instruction of Vx equals kk
            value = GetNibble(opcode, 0, 0x00FF);   //get lower 8 bits i.e. kk
            reg = GetNibble(opcode, 8, 0x0F00);     //gets x from opcode
            pc += 2;
            if(V[reg] == value){
                pc += 2;    //skips instruction
            }
            break;

        case 4:
            //4xkk -> skips instruction if Vx not equal kk
            value = GetNibble(opcode, 0, 0x00FF);
            reg = GetNibble(opcode, 8, 0x0F00);
            pc += 2;
            if(V[reg] != value){
                pc += 2;
            }
            break;

        case 5:
            //5xy0 -> skips instruction if Vx equals Vy
            reg = GetNibble(opcode, 8, 0x0F00);     //gets x from opcode
            reg1 = GetNibble(opcode, 4, 0x00F0);    //gets y from opcode
            pc += 2;
            if(V[reg] == V[reg1]){
                pc += 2;    //skips instruction
            }
            break;

        case 6:
            //6xkk -> sets Vx = kk
            value = GetNibble(opcode, 0, 0x00FF);
            reg = GetNibble(opcode, 8, 0x0F00);
            V[reg] = value;
            pc += 2;
            break;

        case 7:
            //7xkk -> adds kk and Vx and store in Vx
            value = GetNibble(opcode, 0, 0x00FF);
            reg = GetNibble(opcode, 8, 0x0F00);
            V[reg] += value;
            pc += 2;
            break;

        case 8:
            value = GetNibble(opcode, 0, 0x000F);   //gets last 4 bits
            switch(value){
                case 0:
                    //8xy0 -> Stores the value of register Vy in register Vx
                    reg = GetNibble(opcode, 8, 0x0F00);     //gets x
                    reg1 = GetNibble(opcode, 4, 0x00F0);    //gets y
                    V[reg] = V[reg1];
                    pc += 2;
                    break;

                case 1:
                    //8xy1 -> Set Vx = Vx OR Vy
                    reg = GetNibble(opcode, 8, 0x0F00);
                    reg1 = GetNibble(opcode, 4, 0x00F0);
                    V[reg] = V[reg] | V[reg1];
                    pc += 2;
                    break;

                case 2:
                    //8xy2 -> Set Vx = Vx AND Vy
                    reg = GetNibble(opcode, 8, 0x0F00);
                    reg1 = GetNibble(opcode, 4, 0x00F0);
                    V[reg] = V[reg] & V[reg1];
                    pc += 2;
                    break;

                case 3:
                    //8xy3 -> Set Vx = Vx XOR Vy
                    reg = GetNibble(opcode, 8, 0x0F00);
                    reg1 = GetNibble(opcode, 4, 0x00F0);
                    V[reg] = V[reg] ^ V[reg1];
                    pc += 2;
                    break;

                case 4:
                    //8xy4 -> Add Vx and Vy and set VF to 1 if there is carry otherwise 0
                    reg = GetNibble(opcode, 8, 0x0F00);
                    reg1 = GetNibble(opcode, 4, 0x00F0);

                    if(V[reg] + V[reg1] > 255){
                        V[0xF] = 1;
                    }
                    else{
                        V[0xF] = 0;
                    }

                    V[reg] = (uint8_t)(V[reg] + V[reg1]);
                    pc += 2;
                    break;

                case 5:
                    //8xy5 -> subtracts Vx and Vy and set VF to 1 if Vx > Vy otherwise 0
                    reg = GetNibble(opcode, 8, 0x0F00);
                    reg1 = GetNibble(opcode, 4, 0x00F0);

                    if(V[reg] >= V[reg1]){
                        V[0xF] = 1;
                    }
                    else{
                        V[0xF] = 0;
                    }

                    V[reg] -= V[reg1];
                    pc += 2;
                    break;

                case 6:
                    //8xy6 -> shift left Vx by 1, and if LSB of Vx is 1 then set VF to 1 otherwise 0
                    reg = GetNibble(opcode, 8, 0x0F00);
                    V[0xF] = V[reg] & 0x1;   //if LSB is 1 then VF 1 else 0
                    V[reg] = V[reg] >> 1;
                    pc += 2;
                    break;

                case 7:
                    //8xy7 -> subtracts Vx from Vy and set VF to 1 if Vy > Vx else 0
                    reg = GetNibble(opcode, 8, 0x0F00);
                    reg1 = GetNibble(opcode, 4, 0x00F0);

                    if(V[reg1] >= V[reg]){
                        V[0xF] = 1;
                    }
                    else{
                        V[0xF] = 0;
                    }

                    V[reg] = V[reg1] - V[reg];
                    pc += 2;
                    break;

                case 0xE:
                    //8xyE -> shifts left Vx by 1, and if MSB of Vx is 1 then VF is 1 else 0
                    reg = GetNibble(opcode, 8, 0x0F00);
                    V[0xF] = V[reg] >> 7;   //MSB of Vx
                    V[reg] = V[reg] << 1;
                    pc += 2;
                    break;

                default:
                    std::cerr << "Unknown instruction - " << opcode;
                    break;
            }
            break;

        case 9:
            //9xy0 -> skip instrction of Vx not equal Vy
            reg = GetNibble(opcode, 8, 0x0F00);
            reg1 = GetNibble(opcode, 4, 0x00F0);
            pc += 2;
            if(V[reg] != V[reg1]){
                pc += 2;
            }
            break;

        case 0xA:
            //Annn -> set index to nnn
            index = opcode & 0x0FFF;
            pc += 2;
            break;

        case 0xB:
            //Bnnn -> Jump to location nnn + V0
            pc = opcode & 0x0FFF;
            pc += V[0];
            break;

        case 0xC:
            //Cxkk -> random byte AND kk and store it in Vx
            value = GetNibble(opcode, 0, 0x00FF);
            reg = GetNibble(opcode, 8, 0x0F00);
            V[reg] = (rand() % (0xFF + 1)) & value;     //gets random value between 0 to 255(i.e. 256) AND kk(i.e. value)
            pc += 2;
            break;

        case 0xD:{
            //Dxyn -> Display n-byte sprite starting at memory location I at (Vx, Vy), set VF = collision
            reg = GetNibble(opcode, 8, 0x0F00);
            reg1 = GetNibble(opcode, 4, 0x00F0);
            uint8_t x = V[reg];
            uint8_t y = V[reg1];
            uint8_t height = opcode & 0x000F;
            uint8_t width = 8;
            V[0xF] = 0;

            for(unsigned int row = 0; row < height; row++){
                uint8_t spriteByte = memory[index + row];
                for(unsigned int col = 0; col < width; col++){
                    uint8_t spritePixel = spriteByte & (0x80 >> col);
                    uint32_t* screenPixel = &video[((x + col) % 64) + (((y + row) % 32) * 64)];

                    if(spritePixel){
                        if(*screenPixel == 0xFFFFFFFF){
                            V[0xF] = 1;     //collision
                        }
                        *screenPixel ^= 0xFFFFFFFF;
                    }
                }
            }

            drawFlag = true;
            pc += 2;
            break;
        }

        case 0xE:
            value = opcode & 0x00FF;
            switch(value){
                case 0x9E:
                    //Ex9E -> Skip next instruction if key with the value of Vx is pressed.
                    reg = GetNibble(opcode, 8, 0x0F00);
                    pc += 2;
                    if(keypad[V[reg]]){
                        pc += 2;
                    }
                    break;

                case 0xA1:
                    //ExA1 -> Skip next instruction if key with the value of Vx is not pressed.
                    reg = GetNibble(opcode, 8, 0x0F00);
                    pc += 2;
                    if(!keypad[V[reg]]){
                        pc += 2;
                    }
                    break;

                default:
                    std::cerr << "Invalid instruction - " << opcode;
                    break;
            }
            break;

        case 0xF:
            value = opcode & 0x00FF;
            switch(value){
                case 0x07:
                    //Fx07 -> Set Vx = delay timer value
                    reg = GetNibble(opcode, 8, 0x0F00);
                    V[reg] = delayTimer;
                    pc += 2;
                    break;

                case 0x0A:{
                    //Fx0A -> Wait for a key press, store the value of the key in Vx
                    reg = GetNibble(opcode, 8, 0x0F00);
                    bool keyPressed = false;
                    for(unsigned int i = 0; i < 16; i++){
                        if(keypad[i]){
                            keyPressed = true;
                            V[reg] = (uint8_t)i;
                        }
                    }
                    if(keyPressed){
                        pc += 2;
                    }
                    break;
                }

                case 0x15:
                    //Fx15 -> Set delay timer = Vx
                    reg = GetNibble(opcode, 8, 0x0F00);
                    delayTimer = V[reg];
                    pc += 2;
                    break;

                case 0x18:
                    //Fx18 -> Set sound timer = Vx
                    reg = GetNibble(opcode, 8, 0x0F00);
                    soundTimer = V[reg];
                    pc += 2;
                    break;

                case 0x1E:
                    //Fx1E -> Set I = I + Vx
                    reg = GetNibble(opcode, 8, 0x0F00);
                    index += V[reg];
                    pc += 2;
                    break;

                case 0x29:
                    //Fx29 -> set index to location of sprite for digit Vx
                    reg = GetNibble(opcode, 8, 0x0F00);
                    index = FONTSET_ADDRESS + (5 * V[reg]);
                    pc += 2;
                    break;

                case 0x33:
                    //Fx33 -> takes the decimal value of Vx, and places the hundreds digit in memory at location in I, the tens digit at location I+1, and the ones digit at location I+2
                    reg = GetNibble(opcode, 8, 0x0F00);
                    memory[index] = V[reg] % 10;
                    memory[index + 1] = (V[reg] / 10) % 10;
                    memory[index + 2] = V[reg] % 10;
                    pc += 2;
                    break;

                case 0x55:
                    //Fx55 -> Store registers V0 through Vx in memory starting at location I
                    reg = GetNibble(opcode, 8, 0x0F00);
                    for(unsigned int i = 0; i <= reg; i++){
                        memory[index + i] = V[i];
                    }
                    index += reg + 1;
                    pc += 2;
                    break;

                case 0x65:
                    //Fx65 -> Read registers V0 through Vx from memory starting at location I
                    reg = GetNibble(opcode, 8, 0x0F00);
                    for(unsigned int i = 0; i <= reg; i++){
                        V[i] = memory[index + i];
                    }
                    index += reg + 1;
                    pc += 2;
                    break;

                default:
                    std::cerr << "Invalid Instruction - " << opcode;
                    break;

            }
            break;
        default:
            std::cerr << "Invalid Instruction - " << opcode;
            break;
    }

    //update timer
    if(delayTimer > 0){
        --delayTimer;
    }
    if(soundTimer > 0){
        --soundTimer;
    }

 }

Chip8::~Chip8(){}
