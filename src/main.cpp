#include "main.h"
#include "global.h"

enum class SceneMode { TestScene, ManyLights, Sponza, Instanced, InstancedGrid };

int main() {
    Window win(800, 600, "Test");
    win.captureMouse();
    ShaderHandler handler(win);

    Scene sceneOne = testSceneOne();
    Scene lightScene = testManyLightsScene();
    Scene instancedScene = instancedTestScene();
    Scene instancedGrid = instancedGridScene();
    shared<ComplexDrawable> sponza = loadSponza();
    shared<ComplexDrawable> car = LoadComplexDrawableFromFilePath("../src/res/objects/car/scene.gltf");
    shared<ComplexDrawable> phoenix = LoadComplexDrawableFromFilePath("../src/res/objects/phoenix_bird/scene.gltf");
    shared<ComplexDrawable> trophy = LoadComplexDrawableFromFilePath("../src/res/objects/trophy.glb");

    trophy->targets[0].setPos(Vec3(0, 0, 10));

    sceneOne.addToList({&(*car), &(*phoenix), &(*trophy)});

    setUpLighting(handler);

    SceneMode sceneMode = SceneMode::TestScene;
    bool toggleKeyWasPressed = false;
    bool saoToggleKeyWasPressed = false;
    bool sao2ToggleKeyWasPressed = false;

    int frameCount = 0;
    double fpsTimer = glfwGetTime();

    /*
     * BUILD PIPELINE
     */
    GraphicsPipelineItem items[6] = {
        getDLightPipelineItem(handler),
        getGBufferPipelineItemPBR(handler),
        getSAOPipelineItem(handler),
        getSAOBlurHPipelineItem(handler),
        getSAOBlurPipelineItem(handler),
        getLightPassPipelineItemPBR(handler)
    };

    std::span<GraphicsPipelineItem> sItems = items;
    GraphicsPipeline pipeline(sItems, api);

    double prevTime = fpsTimer;
    u32 lastFPS = 0;

    while(win.isOpen())
    {
        double t = glfwGetTime();
        float deltaT = t - prevTime; 
        prevTime = t;

        // Poll events
        win.pollEvents();
        processInput(win, deltaT);

        //applyGravity(pMesh->points);
        //pMesh->updateBuffer();

        frameCount++;
        if (t - fpsTimer >= 1.0) {
            lastFPS = frameCount;
            std::cout << "FPS: " << frameCount << " (" << handler.pLights.size() << " point lights)\n";
            frameCount = 0;
            fpsTimer = t;
        }

        if (win.isKeyPressed(GLFW_KEY_M) && !toggleKeyWasPressed) {
            switch (sceneMode) {
                case SceneMode::TestScene:  sceneMode = SceneMode::ManyLights; break;
                case SceneMode::ManyLights: sceneMode = SceneMode::Sponza;     break;
                case SceneMode::Sponza:     sceneMode = SceneMode::Instanced;  break;
                case SceneMode::Instanced:  sceneMode = SceneMode::InstancedGrid; break;
                case SceneMode::InstancedGrid: sceneMode = SceneMode::TestScene; break;
            }

            handler.pLights.clear();
            switch (sceneMode) {
                case SceneMode::TestScene:  setUpLighting(handler);         break;
                case SceneMode::ManyLights: setUpManyPointLights(handler);  break;
                case SceneMode::Sponza:     setUpSponzaLighting(handler);   break;
                case SceneMode::Instanced:  setUpInstancedLighting(handler); break;
                case SceneMode::InstancedGrid: setUpInstancedGridLighting(handler); break;
            }
        }
        toggleKeyWasPressed = win.isKeyPressed(GLFW_KEY_M);

        if (win.isKeyPressed(GLFW_KEY_N) && !saoToggleKeyWasPressed) {
            handler.showSao = !handler.showSao;
        }
        saoToggleKeyWasPressed = win.isKeyPressed(GLFW_KEY_N);

        if (win.isKeyPressed(GLFW_KEY_C) && !sao2ToggleKeyWasPressed) {
            handler.useSao = !handler.useSao;
        }
        sao2ToggleKeyWasPressed = win.isKeyPressed(GLFW_KEY_C);

        switch (sceneMode) {
            case SceneMode::TestScene:  updateTestSceneOne(t, handler);   break;
            case SceneMode::ManyLights: updateManyLightsScene(t, handler); break;
            case SceneMode::Sponza:     updateSponzaScene(t, handler);     break;
            case SceneMode::Instanced:  updateInstancedScene(t, handler);  break;
            case SceneMode::InstancedGrid: break; // static scene, nothing to update
        }

        // Handle rendering
        win.clear(Color(0.f));

        switch (sceneMode) {
            case SceneMode::TestScene:
                win.draw(sceneOne);
                break;
            case SceneMode::ManyLights:
                win.draw(lightScene);
                break;
            case SceneMode::Sponza:
                win.draw(*sponza);
                break;
            case SceneMode::Instanced:
                win.draw(instancedScene);
                break;
            case SceneMode::InstancedGrid:
                win.draw(instancedGrid);
                break;
        }

        win.display(pipeline);

        // Shader Program time;
        for(auto& item : pipeline.items) {
            std::cout << item.name.value() << ": " << item.executionTime << "ms\n";
        }
        std::cout << deltaT << " : " << lastFPS << "\n";

    }

    return 0;
}

void processInput(Window& win, float deltaT) {
    static bool escapePressed = false;
    float camSpeed = 4.f * deltaT;
    if (win.isKeyPressed(GLFW_KEY_LEFT_SHIFT)) {
        camSpeed *= 2.f;
    }

    if (win.isKeyPressed(GLFW_KEY_ESCAPE)) {
        win.uncaptureMouse();
        escapePressed = true;
    } else if (escapePressed) {
        win.captureMouse();
        escapePressed = false;
    }

    if(win.isKeyPressed(GLFW_KEY_W)) {
        win.cam.MovePos(win.cam.GetCamFront() * camSpeed);
    } else if(win.isKeyPressed(GLFW_KEY_S)) {
        win.cam.MovePos(win.cam.GetCamFront() * -camSpeed);
    } 

    if(win.isKeyPressed(GLFW_KEY_A)) {
        win.cam.MovePos(win.cam.GetCamFront().cross(win.cam.GetCamUp()) * -camSpeed);
    } else if(win.isKeyPressed(GLFW_KEY_D)) {
        win.cam.MovePos(win.cam.GetCamFront().cross(win.cam.GetCamUp()) * camSpeed);
    }

    if (win.isKeyPressed(GLFW_KEY_SPACE)) {
        win.cam.MovePos(win.cam.GetCamUp() * camSpeed);
    } else if (win.isKeyPressed(GLFW_KEY_LEFT_CONTROL)) {
        win.cam.MovePos(win.cam.GetCamUp() * -camSpeed);
    }

    if (win.wasMouseMoved) {
        win.mouseChange.y *= -1;
        win.cam.MoveDirection(win.mouseChange * 0.1f);
    }
}
