#pragma once

// Definicion global de direcciones para Kusi, la Hermana y los Chasquis
public enum class Direccion { Izquierda, Derecha, Arriba, Abajo, Ninguna };

const int PANTALLA_ANCHO = 1280;
const int PANTALLA_ALTO = 720;

// Configuracion de las dimensiones de los Sprites (64x64 pixeles, frame base)
const int SPRITE_ANCHO = 64;
const int SPRITE_ALTO = 64;

// Dimensiones Absolutas del Mapa del Nivel 1
const int MAPA_ANCHO = 60000;
const int MAPA_ALTO = 750;

// Dimensiones Absolutas del Mapa del Nivel 2 (nivel2.png).
const int MAPA2_ANCHO = 4601;
const int MAPA2_ALTO = 500;

// Limites verticales REALES del piso caminable del Nivel 2 (dentro de
// nivel2.png)
const int NIVEL2_LIMITE_Y_ARRIBA = 200;
const int NIVEL2_LIMITE_Y_ABAJO = 800;

// Atributos del Enemigo del Nivel 2 (Arariwa)
const int VELOCIDAD_ARARIWA = 6;
const int DANO_ARARIWA = 15;
int VIDA_ARARIWA = 30; // configurable en FILES/PARAMETERS.txt

// Comportamiento de "rodeo": cuando un Arariwa esta cerca de Kusi, en vez
const int DISTANCIA_ACTIVAR_RODEO = 150; // debajo de esta distancia, empieza a rodear en vez de ir directo
const int RADIO_RODEO_ARARIWA = 70;      // que tan lejos de Kusi se mantiene mientras rodea

// El Nivel 2 tiene varias rondas de enemigos: al morir los 3 de una ronda, aparece la siguiente, hasta completar RONDAS_TOTALES_NIVEL2.
int RONDAS_TOTALES_NIVEL2 = 4; // configurable en FILES/PARAMETERS.txt

// Arariwa Arquero 
int CANTIDAD_ARQUEROS_POR_RONDA = 2; // configurable en FILES/PARAMETERS.txt
const int DISTANCIA_OBJETIVO_ARQUERO = 600;  // distancia que intenta mantener de Kusi
const int FRAMES_DISPARO_ARQUERO = 120;       // 2 segundos entre flechas
const int DANO_FLECHA_ARARIWA = 12;
const int VELOCIDAD_FLECHA = 20;

// Dimensiones del Mapa del Nivel 3 (nivel3.png).
const int MAPA3_ANCHO = 3068;
const int MAPA3_ALTO = 500;

// Limites verticales REALES del piso caminable del Nivel 3, mismo patron
const int NIVEL3_LIMITE_Y_ARRIBA = 267;
const int NIVEL3_LIMITE_Y_ABAJO = 500;

// Atributos del Sacerdote (Willaq Umu) del Nivel 3. No persigue en X
const int VELOCIDAD_SACERDOTE = 5;
const int DANO_SACERDOTE = 15;
const int FRAMES_DISPARO_SACERDOTE = 50; 
int VIDA_SACERDOTE = 60; // configurable en FILES/PARAMETERS.txt

// Ataque definitivo del Sacerdote
const int UMBRAL_ATAQUE_DEFINITIVO_PORCENTAJE = 15;
const int FRAMES_ATAQUE_DEFINITIVO = 90; // 1.5 segundos que dura visible el rayo

// Distancia (en X) que el Sacerdote intenta mantener respecto a Kusi.
const int DISTANCIA_OBJETIVO_SACERDOTE = 700;

// Ataque especial "embestida"
const int FRAMES_EMBESTIDA_SACERDOTE = 360;       // 6 segundos 
const int VELOCIDAD_EMBESTIDA_SACERDOTE = 16;     
const int DISTANCIA_EMBESTIDA_OVERSHOOT = 150;    // cuanto se pasa de largo de Kusi

// Embestida de Kusi exclusiva del Nivel 3. Se activa con K y avanza en la direccion hacia la que Kusi esta mirando.
const int VELOCIDAD_EMBESTIDA_KUSI = 24;      // pixeles recorridos por frame
const int DISTANCIA_EMBESTIDA_KUSI = 320;     // distancia total de la embestida
const int DANO_EXTRA_EMBESTIDA_KUSI = 5;      // se suma al dano base y a las mejoras
const int FRAMES_COOLDOWN_EMBESTIDA_KUSI = 300; // 5 segundos antes de poder volver a embestir

// Atributos y Mecanicas del Jugador (Kusi)
const int VELOCIDAD_JUGADOR = 8;
const int VELOCIDAD_CORRER = 15;
int VIDA_MAX = 100; // configurable en FILES/PARAMETERS.txt
const int FRAMES_INMUNIDAD = 60; // 1 segundo 

// Atributos de la Hermana (Cusi Coyllur)
const int VELOCIDAD_HERMANA = 8;
const int VELOCIDAD_CORRER_HERMANA = 15;
const int RETRASO_HERMANA = 5; // frames de retraso al seguir a Kusi

// Atributos del Enemigo (Chasqui)
const int VELOCIDAD_CHASQUI = 14;
int DANO_CHASQUI = 10; // configurable en FILES/PARAMETERS.txt

// Atributos del proyectil de la Huaraca (piedra lanzada)
const int VELOCIDAD_PROYECTIL = 24; 

// Valores de Puntuacion y Recompensas
const int VALOR_MONEDA = 25;
const int VALOR_COCA = 100;
const int VALOR_NIVEL = 300;

// Configuracion del Motor de Juego 
const int TIMER_MS = 16; // Equivale aproximadamente a 60 fotogramas por segundo (~60 FPS)