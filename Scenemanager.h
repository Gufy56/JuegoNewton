#pragma once

enum GameScene {
    SCENE_TITLE,
    SCENE_TUTORIAL,
    SCENE_MAP,
    SCENE_ZONE1,
    SCENE_ZONE2,
    SCENE_ZONE3,
    SCENE_CREDITS
};

class SceneManager {
public:
    static GameScene currentScene;
    static void setScene(GameScene scene);
};