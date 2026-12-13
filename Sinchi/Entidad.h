#pragma once
#include "Constantes.h"

using namespace System::Drawing;

public ref class CEntidad abstract {
protected:
    // Posicion absoluta en el mapa (0 a MAPA_ANCHO / MAPA_ALTO)
    int mundoX, mundoY;

    // Dimensiones del elemento (64x64 por defecto)
    int ancho, alto;

    // Estado de la entidad en el juego
    bool activo;

    // Imagen completa que contiene los sprites
    Image^ sprite;
    int indexFila;       // Controla la fila (Direccion: Abajo, Izquierda, Derecha, Arriba)
    int indexColumna;    // Controla el frame actual de la animacion (Pasos)
    int maxColumnas;     // Cantidad total de frames por fila

public:
    CEntidad(int x, int y, int ancho, int alto) {
        this->mundoX = x;
        this->mundoY = y;
        this->ancho = ancho;
        this->alto = alto;
        this->activo = true;
        this->sprite = nullptr;
        this->indexFila = 0;
        this->indexColumna = 0;
        this->maxColumnas = 0;
    }

    // Metodos virtuales puros (Obligatorios de implementar en los hijos)
    virtual void dibujar(Graphics^ g, int camaraOffsetX) = 0;
    virtual void mover() = 0;

    // Metodo para gestionar las colisiones en el GameManager.
    //
    // IMPORTANTE: todos los sprites del juego (Jugador, Hermana, Chasqui,
    // Camayoc) se DIBUJAN al doble de su tamano logico (ancho*2, alto*2),
    // para que se vean mas grandes en pantalla sin tener que usar sprites
    // de 128x128 reales. Por eso el hitbox tambien debe usar ancho*2 y
    // alto*2: si no, el area de colision queda mucho mas chica que el
    // sprite que realmente se ve, y las cosas "pasan al lado" sin chocar
    // aunque visualmente se vean tocando.
    Rectangle getHitbox() {
        return Rectangle(mundoX, mundoY, ancho, alto * 2);
    }

    // Propiedades (Getters y Setters administrados)
    property int MundoX { int get() { return mundoX; } void set(int value) { mundoX = value; } }
    property int MundoY { int get() { return mundoY; } void set(int value) { mundoY = value; } }
    property int Ancho { int get() { return ancho; } }
    property int Alto { int get() { return alto; } }
    property bool Activo { bool get() { return activo; } void set(bool value) { activo = value; } }
    property Image^ Sprite { Image^ get() { return sprite; } void set(Image^ value) { sprite = value; } }
};