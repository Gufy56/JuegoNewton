#include "SceneManager.h"

GameScene SceneManager::currentScene = SCENE_TITLE;

void SceneManager::setScene(GameScene scene) {
    currentScene = scene;
}