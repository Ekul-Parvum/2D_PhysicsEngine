/*
Author: Me
Purpose: Learn SDL2, and make a cool thing
Description: Trying to make a simple 2d physics engine
*/

// SDL2
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_mixer.h>

// std
#include <sstream>
#include <vector>

// My Stuff
#include "Global.h"
#include "Window.h"
#include "GameObject.h"
#include "PhysicsEngine.h"
#include "TextureManager.h"
#include "Timer.h"

bool initGame();
bool initSDL2();
void initPhysicsEngine();
void makeGameObjects();
bool loadMedia();
void close();

Ekul::PhysicsEngine physicsEngine = Ekul::PhysicsEngine();

Ekul::TextureManager textureManager = Ekul::TextureManager();

Ekul::GameObject gameObject = Ekul::GameObject(&physicsEngine);

std::vector<Ekul::GameObject*> gameObjects;

int main(int argc, char* args[]) 
{
    printf("Starting\n");
    
    if(!initGame())
    {
        printf("[main() Line %d] initGame() failed.\n", __LINE__);
    }
    else
    {
        bool quit = false;

        SDL_Event event;

        Ekul::Timer fpsCapTimer;

        gameObject.setHeight(50);
        gameObject.setWidth(70);

        while (!quit)
        {
            fpsCapTimer.start();

            // Clear screen:
            printf("\033[H\033[2J");
            printf("--- ---| FRAME START |--- ---\n");

            // Handle events on queue:
            while (SDL_PollEvent(&event) != 0)
            {
                // If user clicks the x to quit
                if (event.type == SDL_QUIT)
                {
                    quit = true;
                }

                if (event.type == SDL_KEYDOWN)
                {
                    if (event.key.keysym.sym == SDLK_w && !event.key.repeat)
                    {
                        gameObject.setYVelocity(-5);
                    }
                }


                // Handle window events
                Global::gWindow.handleEvent(event);
            }

            // User input
            const Uint8* currentKeyStates = SDL_GetKeyboardState( NULL );
            const int speed = 5;
            if (currentKeyStates[ SDL_SCANCODE_A ])
            {
                gameObject.moveCenterPos(-speed, 0);
            }
            if (currentKeyStates[ SDL_SCANCODE_D ])
            {
                gameObject.moveCenterPos(speed, 0);
            }
            // if (currentKeyStates[ SDL_SCANCODE_W ])
            // {
            //     gameObject.moveCenterPos(0, -speed);
            // }
            // if (currentKeyStates[ SDL_SCANCODE_S ])
            // {
            //     gameObject.moveCenterPos(0, speed);
            // }
            if (currentKeyStates[ SDL_SCANCODE_RIGHT ])
            {
                gameObject.rotateAngle(5);
            }
            if (currentKeyStates[ SDL_SCANCODE_LEFT ])
            {
                gameObject.rotateAngle(-5);
            }

            physicsEngine.applyVelocities();

            if (!Global::gWindow.isMinimized())
            {
                // Clear Screen
                SDL_SetRenderDrawColor( Global::gRenderer, 0xAA, 0xAA, 0xAA, 0xAA );
                SDL_RenderClear(Global::gRenderer);

                // Render:
                gameObject.render(Global::gRenderer);
                

                for (int i = 0; i < (int)gameObjects.size(); i++)
                {
                    gameObjects[i]->render(Global::gRenderer);
                }

                // Present to window:
                SDL_RenderPresent(Global::gRenderer);
            }

            // If we are still below the FPS cap, then wait a bit until starting the next frame:
            int millisecondsPassedInThisFrame = fpsCapTimer.getTicks();
            if (millisecondsPassedInThisFrame < Constants::MILLISECONDS_PER_FRAME)
            {
                // Wait until we hit the frame cap:
                SDL_Delay(Constants::MILLISECONDS_PER_FRAME - millisecondsPassedInThisFrame);
            }
        }
    }

    close();
    
    return 0;
}

#pragma region functions
/// @brief Initializes everything needed for the game to run
/// @return True if everything initialized suceessfully - false otherwise
bool initGame()
{
    bool success = true;

    initPhysicsEngine();
    makeGameObjects();

    if(!initSDL2())
    {
        printf("[Main - initGame() Line %d] initSDL2() failed.\n", __LINE__);
        success = false;
    }
    else
    {
        if (!loadMedia())
        {
            printf("[Main - initGame() Line %d] loadMedia() failed.\n", __LINE__);
            success = false;
        }
    }

    return success;
}

/// @brief Initializes SDL2 stuff, including SDL_Window and SDL_Renderer
/// @return True if everything initialized suceessfully - false otherwise
bool initSDL2()
{
     // Initialization flag
    bool success = true;


    //Initialize SDL
    if(SDL_Init(SDL_INIT_VIDEO) < 0)
    {
        printf("[Line %d] SDL could not initialize! SDL_Error: %s\n", __LINE__, SDL_GetError());
        success = false;
    }
     else
    {
        
        //Create window
        if(!Global::gWindow.init())
        {
            printf("[Line %d] Window could not be created! SDL_Error: %s\n", __LINE__, SDL_GetError());
            success = false;
        }
        else
        {
            // Create Renderer:
            Global::gRenderer = Global::gWindow.createRenderer();
            if (Global::gRenderer == NULL)
            {
                printf("[Line %d] Renderer could not be created! SDL_Error: %s\n", __LINE__, SDL_GetError());
                success = false;
            }
            else
            {
                // Init Renderer color
                Uint8 greyScaleNumber = 0xAA;
                SDL_SetRenderDrawColor(Global::gRenderer, greyScaleNumber, greyScaleNumber, greyScaleNumber, greyScaleNumber);
            }
        }
    }

    // Init PNG Loading from SDL_image
    int imgFlags = IMG_INIT_PNG;
    if (!(IMG_Init(imgFlags) & imgFlags))
    {
        printf("[Line %d] SDL_image could not init! SDL_Error: %s\n", __LINE__, IMG_GetError());
        success = false;
    } 

    // Init SDL_ttf
    if (TTF_Init() == -1)
    {
        printf("[Line %d] SDL_ttf could not init! Error: %s\n", __LINE__, TTF_GetError());
        success = false;
    } 

    return success;
}

/// @brief Gives the physicsEngine all the values it needs to run
void initPhysicsEngine()
{
    physicsEngine.setGravity(0.05);
    physicsEngine.setLowerBound(Constants::SCREEN_HEIGHT);
    physicsEngine.setUpperBound(0);
    physicsEngine.setRightBound(Constants::SCREEN_WIDTH);
    physicsEngine.setLeftBound(0);

}

/// @brief Makes all the game objects - uses physicsEngine to give them their physics objects
void makeGameObjects()
{
    // Init gameobjects
    for (int i = 0; i < 50; i++)
    {
        gameObjects.push_back(new Ekul::GameObject(&physicsEngine));
    }
}

/// @brief Loads all the media into the objects they need to be in.
/// @return True if everything loaded suceessfully - false otherwise
bool loadMedia()
{
    bool success = true;

    // Load texture 
    if (!gameObject.loadImageFromFile(Global::gRenderer, &textureManager, Constants::FilePaths::plainColor))
    {
        printf("[Line %d] Couldn't load text to texture\n", __LINE__);
        success = false;
    }
    else
    {
        gameObject.setTextureClip({0, 0, 1, 1});
    }

    

    for (int i = 0; i < (int)gameObjects.size(); i++)
    {
        if (!gameObjects[i]->loadImageFromFile(Global::gRenderer, &textureManager, Constants::FilePaths::plainColor))
        {
            printf("[Line %d] Couldn't load image to texture\n", __LINE__);
            success = false;
        }
        else
        {
            gameObjects[i]->setTextureClip({3, 0, 1, 1});
            gameObjects[i]->setWidth(30);
            gameObjects[i]->setHeight(50);
            gameObjects[i]->rotateAngle(i * 45);
            gameObjects[i]->setCenterPos(i * (Constants::SCREEN_WIDTH / gameObjects.size()), i * (Constants::SCREEN_HEIGHT / gameObjects.size()));
        }
    }

    return success;
}

/// @brief Frees memory
void close()
{
    // Free gameobject
    gameObject.free();
    for (int i = 0; i < (int)gameObjects.size(); i++)
    {
        delete gameObjects[i];
    }

    SDL_DestroyRenderer( Global::gRenderer );
    Global::gWindow.free();

    physicsEngine.free();
    textureManager.free();
    
    //Quit SDL subsystems
    TTF_Quit();
    IMG_Quit();
    SDL_Quit();
    
}
#pragma endregion