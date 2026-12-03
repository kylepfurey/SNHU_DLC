#include <iostream>
#include <chrono>

#include <Timestamp.hpp>
#include <Config.hpp>
#include <Window.hpp>
#include <Text.hpp>
#include <Controller.hpp>
#include <Camera.hpp>
#include <Drone.hpp>

using namespace std;
using namespace chrono;
using namespace dlc;

//
// main()'s job is to simply initialize our classes and connect them.
// Multithreading doesn't play nicely with SDL, so our new solution is
// to prioritize input over rendering. We can do this by deferring
// the camera buffer rendering by its framerate.
//
int main() {
    // Create thread objects
    Config CONFIG; // Access with CONFIG.value("property", defaultValue)
    ReloadConfig(CONFIG);
    Window window;
    if (!window.IsValid()) {
        return -1;
    }
    Text text("Calibri.ttf");
    if (!text.IsValid()) {
        return -1;
    }
    Controller controller;
    Camera camera;
    Drone drone;
    bool running = true;
    steady_clock::time_point timePoint = steady_clock::now();
    steady_clock::time_point refreshTime = timePoint;
    double deltaTime = 1.0;

    while (running) {
        // Handle events
        while (window.UpdateEvent()) {
            if (window.ShouldClose()) {
                Timestamp(cout);
                cout << "Quitting." << endl;
                running = false;
            } else if (window.GetEvent().type == SDL_EVENT_KEY_DOWN) {
                switch (window.GetEvent().key.key) {
                    default:
                        break;
                    // Escape - Quit the program
                    case SDLK_ESCAPE:
                        Timestamp(cout);
                        cout << "Quitting." << endl;
                        running = false;
                        break;
                    // 1 - Refresh the camera
                    case SDLK_1:
                        if (!camera.IsConnected()) {
                            Timestamp(cout);
                            cout << "Reconnecting camera." << endl;
                            camera.Reconnect();
                        }
                        break;
                    // 2 - Refresh the controller
                    case SDLK_2:
                        if (!controller.IsConnected()) {
                            Timestamp(cout);
                            cout << "Reconnecting controller." << endl;
                            controller.Reconnect();
                        }
                        break;
                    // 0 - Refresh the config file
                    case SDLK_0:
                        Timestamp(cout);
                        cout << "Reloading Config.json." << endl;
                        ReloadConfig(CONFIG);
                        break;
                }
            }
        }

        // Update input
        controller.Update();

        // Check for a new frame to render
        if (timePoint >= refreshTime) {
            // Clear screen
            window.ClearScreen();

            // Render video feed
            camera.Render(window.GetRenderer());

            // Display title text
            text << "SNHU DLC";
            text.Render(
                window.GetRenderer(),
                {0.5f, 0.0f},
                {255, 255, 255, 255},
                {0.5f, 0.0f},
                {0, 0, 0, 255}
            );

            // Display controller status
            bool controllerConnected = controller.IsConnected();
            text << "Controller";
            text.Render(
                window.GetRenderer(),
                {0.0f, 0.5f},
                {
                    static_cast<Uint8>(controllerConnected ? 0 : 255),
                    static_cast<Uint8>(controllerConnected ? 255 : 0),
                    0,
                    255
                },
                {0.0f, 0.0f},
                {0, 0, 0, 255}
            );

            // Display camera status
            bool cameraConnected = camera.IsConnected();
            text << "Camera";
            text.Render(
                window.GetRenderer(),
                {0.0f, 0.5f},
                {
                    static_cast<Uint8>(cameraConnected ? 0 : 255),
                    static_cast<Uint8>(cameraConnected ? 255 : 0),
                    0,
                    255
                },
                {0.0f, 1.0f},
                {0, 0, 0, 255}
            );

            // Display stick inputs
            SDL_FPoint leftStick = controller.GetLeftStick();
            text << '{' << leftStick.x << ", " << leftStick.y << "} LS";
            text.Render(
                window.GetRenderer(),
                {1.0f, 0.5f},
                {0, 0, 255, 255},
                {1.0f, 1.0f},
                {0, 0, 0, 255}
            );
            SDL_FPoint rightStick = controller.GetRightStick();
            text << '{' << rightStick.x << ", " << rightStick.y << "} RS";
            text.Render(
                window.GetRenderer(),
                {1.0f, 0.5f},
                {255, 255, 0, 255},
                {1.0f, 0.0f},
                {0, 0, 0, 255}
            );

            // Display framerate
            text << "FPS: " << (deltaTime > 0.0 ? static_cast<int>(1.0 / deltaTime) : 0);
            text.Render(
                window.GetRenderer(),
                {0.0f, 0.0f},
                {255, 255, 255, 255},
                {0.0f, 0.0f},
                {0, 0, 0, 255}
            );

            // Render screen
            window.UpdateScreen();

            // Update refresh time
            int frameRate = CONFIG.value("frameRate", Camera::FRAME_RATE);
            refreshTime = timePoint + duration_cast<steady_clock::duration>(
                              duration<double>(1.0 / static_cast<double>(frameRate))
                          );
        }

        // Update delta time
        steady_clock::time_point current = steady_clock::now();
        deltaTime = duration_cast<duration<double> >(current - timePoint).count();
        timePoint = current;
    }

    return 0;
}
