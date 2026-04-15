#include <SDL2/SDL_events.h>
#include <SDL2/SDL_render.h>
#include <SDL2/SDL_video.h>
#include <zconf.h>
#include <iostream>
#include "SDL2/SDL.h"
#include "chip8.h"

//keypad key mapping
uint8_t keymap[16] = {
    SDLK_x,
    SDLK_1,
    SDLK_2,
    SDLK_3,
    SDLK_q,
    SDLK_w,
    SDLK_e,
    SDLK_a,
    SDLK_s,
    SDLK_d,
    SDLK_z,
    SDLK_c,
    SDLK_4,
    SDLK_r,
    SDLK_f,
    SDLK_v,
};

int main(int argc, char* argv[]){
    if(argc != 2){
        std::cout << "Usage: chip8 <ROM_FILE>" << std::endl;
        return 1;
    }

    Chip8 chip8;
    if(!chip8.LoadRom(argv[1])){
        std::cerr << "Could not load ROM. Kindly check the path\n" << std::endl;
        exit(1);
    }

    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Texture *texture;
    const int height = 320, width = 640;

    if(SDL_Init(SDL_INIT_EVERYTHING) < 0){
        std::cerr << "Error Initializing SDL " << SDL_GetError() << std::endl;
        SDL_Quit();
        exit(1);
    }

    window = SDL_CreateWindow("Chip8 Emulator", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, width, height, SDL_WINDOW_SHOWN);

    if(window == nullptr){
        std::cerr << "Error Creating window " << SDL_GetError() << std::endl;
        SDL_Quit();
        exit(1);
    }

    renderer = SDL_CreateRenderer(window, -1, 0);

    if(renderer == nullptr){
        std::cerr << "Error Initializing renderer " << SDL_GetError() << std::endl;
        SDL_Quit();
        exit(1);
    }

    SDL_RenderSetLogicalSize(renderer, width, height);

    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, 64, 32);

    if(texture == nullptr){
        std::cerr << "Error Initializing texture " << SDL_GetError() << std::endl;
        SDL_Quit();
        exit(1);
    }

    while(true){
        chip8.Cycle();

        SDL_Event event;
        while(SDL_PollEvent(&event)){
            if(event.type == SDL_QUIT){
                exit(0);
            }

            if(event.type == SDL_KEYDOWN){
                if(event.key.keysym.sym == SDLK_ESCAPE){
                    exit(0);
                }

                //check for pressed key
                for(int i = 0; i < 16; i++){
                    if(event.key.keysym.sym == keymap[i]){
                        chip8.SetKeypad(i, 1);  //key pressed
                    }
                }
            }

            if(event.type == SDL_KEYUP){
                for(int i = 0; i < 16; i++){
                    if(event.key.keysym.sym == keymap[i]){
                        chip8.SetKeypad(i, 0);  //key released
                    }
                }
            }
        }

        if(chip8.drawFlag){
            chip8.drawFlag = false;
            uint32_t pixels[32 * 64];

            for(int i = 0; i < 2048; i++){
                if(chip8.GetDisplay(i) == 0){
                    pixels[i] = 0xFF000000;
                }
                else{
                    pixels[i] = 0xFFFFFFFF;
                }
            }

            SDL_UpdateTexture(texture, NULL, pixels, 64 * sizeof(uint32_t));
            SDL_RenderClear(renderer);      //clear screen and render
            SDL_RenderCopy(renderer, texture, NULL, NULL);
            SDL_RenderPresent(renderer);
        }
        usleep(1200);
    }
}
