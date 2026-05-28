#include <GL/freeglut.h>
#include "Game.h"

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(800, 600);
    glutCreateWindow("Leyes de Newton");

    Game::init();

    glutDisplayFunc(Game::render);
    glutTimerFunc(16, Game::update, 0);
    glutKeyboardFunc(Game::keyDown);
    glutKeyboardUpFunc(Game::keyUp);
    glutSpecialFunc(Game::specialKeyDown);
    glutSpecialUpFunc(Game::specialKeyUp);
    glutMouseFunc(Game::mouseClick);       // click del boton de inicio
    glutPassiveMotionFunc(Game::mouseMove); // hover (opcional)

    glutMainLoop();
    return 0;
}