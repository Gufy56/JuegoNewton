============================================================
  LEYES DE NEWTON — Videojuego Educativo 2D
  Desarrollado por: Vega Hurtado Braulio Eduardo
  Instituto Tecnologico de Ciudad Juarez — Graficacion
============================================================

  Musica original: Gael Alejandro Mata Reyes I.S.C.
  Tester:          Victor Manuel Vega Hurtado

------------------------------------------------------------
  DESCRIPCION
------------------------------------------------------------

Videojuego educativo de plataformas 2D desarrollado en C++
con OpenGL y FreeGLUT que enseña las tres Leyes de Newton
de forma interactiva:

  - Nivel 1: Ley de Inercia (suelo de hielo vs friccion)
  - Nivel 2: F = m x a  (carreta y fardos de heno)
  - Nivel 3: Accion y Reaccion (Cuna de Newton + carrito)

------------------------------------------------------------
  REQUISITOS DEL SISTEMA
------------------------------------------------------------

  - Windows 10 / 11
  - Compilacion en modo x86 (Win32) — REQUERIDO
  - Visual Studio 2019 o superior  (MSVC)
  - Tarjeta grafica compatible con OpenGL 2.1 o superior

------------------------------------------------------------
  CONTENIDO DEL REPOSITORIO
------------------------------------------------------------

El repositorio contiene unicamente el codigo fuente y
los recursos del juego. No incluye archivo de solucion
(.sln) ni de proyecto (.vcxproj): el usuario debe crear
un proyecto nuevo en Visual Studio y agregar los archivos.

  Archivos fuente (.cpp / .h):
    main.cpp
    Game.cpp / Game.h
    Player.cpp / Player.h
    Box.cpp / Box.h
    Platform.cpp / Platform.h
    BackgroundLayer.cpp / BackgroundLayer.h
    Texture.cpp / Texture.h
    AudioManager.cpp / AudioManager.h
    SceneManager.cpp / SceneManager.h
    TitleScreen.cpp / TitleScreen.h
    TutorialOverlay.cpp / TutorialOverlay.h
    HouseScreen.cpp / HouseScreen.h
    Zone1.cpp / Zone1.h
    Zone2.cpp / Zone2.h
    Zone3.cpp / Zone3.h

  Carpeta de recursos:
    assets\   <- sprites (.png) y sonidos (.mp3)

------------------------------------------------------------
  PASO 1 — CLONAR O DESCARGAR EL REPOSITORIO
------------------------------------------------------------

Opcion A — con Git:
  git clone https://github.com/TU_USUARIO/TU_REPO.git

Opcion B — sin Git:
  En GitHub haz clic en  Code > Download ZIP
  y descomprime la carpeta en tu equipo.

------------------------------------------------------------
  PASO 2 — DESCARGAR E INSTALAR FreeGLUT
------------------------------------------------------------

  URL de descarga (paquete MSVC precompilado):
  https://www.transmissionzero.co.uk/software/freeglut-devel/

  Elige: "freeglut 3.x.x MSVC Package"

  Una vez descomprimido:

  a) Copia  freeglut\include\GL\  dentro de:
       C:\Program Files (x86)\Microsoft Visual Studio\
       ...\VC\Tools\MSVC\<version>\include\
     (pega toda la carpeta GL\ ahi dentro)

  b) Copia  freeglut\lib\x86\freeglut.lib  dentro de:
       C:\Program Files (x86)\Microsoft Visual Studio\
       ...\VC\Tools\MSVC\<version>\lib\x86\

  c) Copia  freeglut\bin\x86\freeglut.dll  dentro de:
       la carpeta raiz del proyecto clonado
       (donde estan los archivos .cpp)

------------------------------------------------------------
  PASO 3 — DESCARGAR E INSTALAR FMOD ENGINE
------------------------------------------------------------

  URL de descarga:
  https://www.fmod.com/download

  En la pagina de descargas:
    1. Haz clic en "FMOD Engine"
    2. En la lista de versiones selecciona la version
       que corresponde a TU sistema operativo:
         Windows  ->  "FMOD Engine  |  Windows"
         Mac      ->  "FMOD Engine  |  macOS"
         Linux    ->  "FMOD Engine  |  Linux"
    3. Descarga el instalador y ejecutalo.
       Ruta de instalacion por defecto:
         C:\Program Files (x86)\FMOD SoundSystem\
         FMOD Studio API Windows\

  NOTA: Se requiere una cuenta gratuita en fmod.com
  para descargar. La licencia gratuita cubre proyectos
  educativos y no comerciales sin ningun cargo.

  Una vez instalado, copia dentro de la carpeta
  raiz del proyecto (donde estan los .cpp):

    ...\api\core\lib\x86\fmod.dll

------------------------------------------------------------
  PASO 4 — CREAR EL PROYECTO EN VISUAL STUDIO
------------------------------------------------------------

  1. Abre Visual Studio y selecciona:
       Crear un proyecto nuevo

  2. Elige la plantilla:
       "Aplicacion de consola"  (C++)
     o bien:
       "Proyecto vacio"  (C++)

     Asegurate de seleccionar C++, no C# ni otro.

  3. En "Ubicacion" pon la carpeta donde clonaste
     el repositorio. Puedes llamar al proyecto
     como quieras (ej. LeyesDeNewton).

  4. Una vez creado el proyecto, en el Explorador
     de soluciones haz clic derecho sobre el proyecto
     y selecciona:
       Agregar > Elemento existente...
     Selecciona TODOS los archivos .cpp y .h del
     repositorio y haz clic en Agregar.

  5. Configura las DEPENDENCIAS en Propiedades del
     Proyecto (clic derecho sobre el proyecto >
     Propiedades). Asegurate de estar en la
     configuracion  x86 | Debug  (o All Configurations):

     -- Includes de FMOD --
     C/C++ > Directorios de inclusion adicionales:
       C:\Program Files (x86)\FMOD SoundSystem\
       FMOD Studio API Windows\api\core\inc\

     -- Libreria de FMOD --
     Enlazador > Directorios de biblioteca adicionales:
       C:\Program Files (x86)\FMOD SoundSystem\
       FMOD Studio API Windows\api\core\lib\x86\

     -- Dependencia del enlazador --
     Enlazador > Entrada > Dependencias adicionales:
       fmod_vc.lib
       opengl32.lib
       glu32.lib
       freeglut.lib

  6. Configura el Directorio de trabajo para que
     el juego encuentre la carpeta assets\ al ejecutar:
     Propiedades > Depuracion > Directorio de trabajo:
       $(ProjectDir)
     (esto apunta a la carpeta donde estan los .cpp)

  7. Compila con  Ctrl + Shift + B

  8. Ejecuta con  Ctrl + F5

------------------------------------------------------------
  ESTRUCTURA FINAL ESPERADA
------------------------------------------------------------

Antes de ejecutar, la carpeta raiz del proyecto debe
verse asi:

  LeyesDeNewton\         <- carpeta del repositorio
  |
  |-- main.cpp
  |-- Game.cpp / Game.h
  |-- ... (resto de .cpp y .h)
  |
  |-- assets\
  |    |-- idle.png
  |    |-- walk.mp3
  |    |-- ... (todos los sprites y sonidos)
  |
  |-- freeglut.dll       <- copiado en Paso 2c
  |-- fmod.dll           <- copiado en Paso 3

------------------------------------------------------------
  CONTROLES DEL JUEGO
------------------------------------------------------------

  Movimiento general:
    A / D            Moverse izquierda / derecha
    Shift + A/D      Correr
    Espacio          Saltar (disponible tras el tutorial)
    E                Interactuar / cargar / lanzar

  Nivel 1 — Ley de Inercia:
    G                Alternar hielo / suelo nevado
    C                Alternar camara Newton / caja

  Nivel 3 — Accion y Reaccion:
    E (cerca cuna)         Activar Cuna de Newton
    E (cerca carrito)      Subir / bajar del carrito
    E (en carrito          Lanzar caja y recibir
       con caja)           el impulso de reaccion

------------------------------------------------------------
  PROBLEMAS COMUNES
------------------------------------------------------------

  "No se encontro fmod.dll" al ejecutar
    -> Copia fmod.dll a la carpeta raiz del proyecto
       (donde estan los archivos .cpp).

  "No se encontro freeglut.dll" al ejecutar
    -> Copia freeglut.dll a la misma carpeta.

  El juego abre pero no muestra texturas
    -> Verifica que assets\ este en la misma carpeta
       que los .cpp, no en Debug\ ni Release\.

  No hay sonido al ejecutar
    -> Verifica que los .mp3 esten dentro de assets\.
       El juego funciona sin sonido si faltan archivos;
       no muestra error en pantalla.

  Error de compilacion: no se encuentra 'GL/freeglut.h'
    -> Verifica el Paso 2a: la carpeta GL\ debe estar
       en el directorio de includes de Visual Studio.

  Error LNK2019: simbolo externo sin resolver (FMOD)
    -> Verifica que fmod_vc.lib este agregado en
       Enlazador > Entrada > Dependencias adicionales
       (ver Paso 4, punto 5).

------------------------------------------------------------
  CREDITOS
------------------------------------------------------------

  Desarrollo:     Vega Hurtado Braulio Eduardo
  Musica:         Gael Alejandro Mata Reyes I.S.C.
  Pruebas:        Victor Manuel Vega Hurtado
  Docente:        Ing. Rosales Morales Noe Ramon
  Institucion:    Instituto Tecnologico de Ciudad Juarez
                  Tecnologico Nacional de Mexico

------------------------------------------------------------
  LICENCIAS DE TERCEROS
------------------------------------------------------------

  FreeGLUT   — Licencia MIT / X Consortium License
               https://freeglut.sourceforge.net/

  FMOD       — Licencia gratuita para uso educativo
               y no comercial. Terminos completos en:
               https://www.fmod.com/licensing

  STB_IMAGE  — Dominio publico (stb by Sean Barrett)
               https://github.com/nothings/stb

------------------------------------------------------------
