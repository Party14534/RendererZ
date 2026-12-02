#include "Window.h"
#include "Shaders/Shaders.h"

Window::Window(u32 _width, u32 _height, std::string windowName) :
    width(_width),
    height(_height),
    windowName(windowName),
    mouse((float)_width / 2.f, (float)_height / 2.f),
    _api(std::make_shared<OpenGLAPI>(_width, _height, windowName))
{
    api = _api;
    api->createWindow();
    width = api->width;
    height = api->height;

    // Create perspective matrices
    cam.BuildPerspectiveMatrices(width, height);

    // Set callbacks
    api->setResizeCallback(framebuffer_size_callback);
    api->setCursorPosCallback(mouseCallback);
    
    // Set mouse position
    mouse.pos = api->getCursorPos();

    // Enable depth testing
    api->setDepthTest(true);
    api->setSRGB(true);
    api->setCullFace(true);

    // Reserve targets beforehand to not face large penalty at launch
    renderTargets.reserve(128);
}

Window::~Window() {
    glfwTerminate();
}

void Window::display(GraphicsPipeline& pipeline) {
    pipeline.runPipeline(renderTargets);
    renderTargets.clear();
    api->swapBuffers();
}

bool Window::isOpen() {
    return api->isWindowOpen();
}

void Window::clear(Color c) {
    glClearColor(0., 0., 0., 1.);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    //if (skyBox != nullptr) skyBox->map.bind(SKYBOX_TEXTURE_UNIT);
}

void Window::draw(IRenderable& d) {
    renderTargets.push_back(&d);
}

void Window::draw(Scene& s) {
    for (auto& target : s.sceneObjects) { 
        renderTargets.push_back(target); 
    }
}


/*
 * Events
 */
void Window::pollEvents() {
    glfwPollEvents();
    wasMouseMoved = false;

    if (frameCallbackFlag) {
        width = frameCallbackWidth;
        height = frameCallbackHeight;
        api->width = frameCallbackWidth;
        api->height = frameCallbackHeight;

        // Build perspective matrices
        cam.BuildPerspectiveMatrices(width, height);

        // TODO: rebuild gBuffer

        frameCallbackFlag = false;
    }

    if (mouseCallbackFlag) {
        // The cursor callback reports absolute positions; convert to a
        // frame-to-frame delta relative to the last position we stored.
        float dx = (float)(mouseCallbackX - mouse.pos.x);
        float dy = (float)(mouse.pos.y - mouseCallbackY); // screen-y grows downward; invert

        mouseChange = Vec2(dx, dy);

        mouse.pos.x = mouseCallbackX;
        mouse.pos.y = mouseCallbackY;

        mouseCallbackFlag = false;
        wasMouseMoved = true;
    }
}

void Window::captureMouse() {
    api->captureMouse(true);
}

void Window::uncaptureMouse() {
    api->captureMouse(false);
}

bool Window::isKeyPressed(u32 keycode) {
    return api->isKeyPressed(keycode);
}

/*
 * Callbacks
 */

void Window::mouseCallback(GLFWwindow* win, double xPos, double yPos) {
    mouseCallbackFlag = true;
    mouseCallbackX = xPos;
    mouseCallbackY = yPos;
}

void Window::framebuffer_size_callback(GLFWwindow* win, int _width, int _height) {
    glViewport(0, 0, _width, _height);
    frameCallbackFlag = true;
    frameCallbackWidth = _width;
    frameCallbackHeight = _height;
}

