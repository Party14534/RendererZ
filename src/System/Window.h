#ifndef WINDOW_H
#define WINDOW_H

#include <list>
#include <string>
#include <vector>

#include "../Objects/Drawable.h"
#include "../Math/math.h"
#include "../Shaders/Shaders.h"
#include "Camera.h"
#include "../Input/Input.h"
#include "../Objects/LightSource.h"
#include "../Objects/SkyBox.h"
#include "../Objects/Scene.h"
#include "FrameBuffer/FrameBuffer.h"
#include "GraphicsAPI/GraphicsPipeline.h"
#include "GraphicsAPI/GraphicsAPI.h"
#include "../ShaderCode/ShaderCode.h"

struct Window {
    // Window variables
    u32 width, height;
    std::string windowName;

    Camera cam;
    std::vector<IRenderable*> renderTargets;
    shared<GraphicsAPI> _api;

    // Input
    Mouse mouse;
    bool wasMouseMoved;
    Vec2 mouseChange;

    
    Window(u32 _width, u32 _height, std::string windowName);
    ~Window();

    void display(GraphicsPipeline& pipeline);
    bool isOpen();
    void clear(Color c);
    void draw(IRenderable& d);
    void draw(Scene& scene);

    // Events
    void pollEvents();
    void captureMouse();
    void uncaptureMouse();
    bool isKeyPressed(u32 keycode);
    void createKeyReleaseCallback(u32 keycode);
    Vec2 GetMouseChange();

    // Callbacks
    static void mouseCallback(GLFWwindow* win, double xPos, double yPos);
    static void framebuffer_size_callback(GLFWwindow* win, int _width, int _height);
};

#endif
