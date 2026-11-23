#ifndef TEST_H
#define TEST_H
// Modos de prueba: build.bat "EXTRA_FLAGS=-DTEST_..." (borrar antes out/src/main.o y out/src/*.d). Los builds de prueba se saltan la
// pantalla de carga, la intro y el titulo, y traen el modo desarrollador activado. BlastEm no recibe teclas con otra ventana al frente:
// por eso las pruebas llevan secuencias guiadas.
//
//  Empezar en una pantalla      TEST_SCREEN=n TEST_X=x TEST_Y=y
//  Mando guiado + x/y/vida/pantalla en la fila 27
//                               TEST_INPUT (sola: anda a la derecha saltando), y con ella una secuencia:
//                               TEST_AIM (disparo en las 4 direcciones), TEST_WALKR (andar a la derecha), TEST_PAUSE (abre la pausa
//                               y baja a EXIT), TEST_FEET (sube a los pies del pulpo)
//  Heroe                        TEST_JUMPSTART (empieza saltando), TEST_LONGSHOT (con la Tommy Gun), TEST_DIE (1 de vida: muerte, GAME OVER)
//  Jefe (con TEST_SCREEN=41)    TEST_BOSS (torretas), + TEST_BOSSEND (muere ya), TEST_BOSSHIT (destello), TEST_NOWAIT (final sin tecla)
//  Objetos                      TEST_BOMB (bombona destruida: puerta 8 abierta)
//  Mapa de la pausa             TEST_MAP (con TEST_INPUT: se abre con media cueva visitada), + TEST_MAPCLOSE (se cierra a los 120 fotogramas)
//  Estadisticas                 TEST_STATS (informe con datos inventados al empezar)
//  Titulo y menus               TEST_TITLE (pasa por el titulo), TEST_TITLEAUTO (+ TEST_OPTAUTO), TEST_OPTIONS, TEST_CREDITS, TEST_ROLL
//  Intro                        TEST_INTRO (pantalla de carga e intro aunque sea un build de prueba)
//  Opciones                     TEST_LANG=n (0 EN, 1 ES, 2 FR), TEST_MD (MODO MD activado)
//  Medidas                      TEST_LOADTIME (vblanks de cargar las 49 pantallas)

// build de prueba que va directo a la partida
#if defined(TEST_SCREEN) || defined(TEST_INPUT) || defined(TEST_DIE) || defined(TEST_LONGSHOT) || defined(TEST_LOADTIME)
#define TEST_GAME 1
#endif

#endif
