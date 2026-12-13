#pragma once
#include "Entidad.h"

using namespace System;
using namespace System::Drawing;

// ============================================================
//  CCamayoc
//  El mercader (cuy) en la zona segura del final del Nivel 1.
//  No se mueve, no tiene vida ni ataca: solo se queda quieto
//  esperando a Kusi. Por eso hereda directo de CEntidad, sin
//  pasar por CPersonaje ni CEnemigo (no necesita vida ni dano).
//
//  COMO TANTEAR LA POSICION:
//  Cambia los numeros x, y que se le pasan al crear CCamayoc en
//  GameManager.h (metodo CrearChasquis o donde se instancie).
//  x = posicion horizontal dentro del mapa (debe caer dentro de
//      la zona del frameExtra, es decir, x >= inicioFrameExtra)
//  y = posicion vertical (altura dentro de la pantalla)
// ============================================================
public ref class CCamayoc : public CEntidad {
private:
    Image^ spriteQuieto; // cuy.png, sprite unico 64x64, sin animacion

public:
    CCamayoc(int x, int y) : CEntidad(x, y, SPRITE_ANCHO, SPRITE_ALTO) {
        spriteQuieto = nullptr;
    }

    // No se mueve nunca: el metodo existe solo porque CEntidad lo exige.
    virtual void mover() override {}

    virtual void dibujar(Graphics^ g, int camaraOffsetX) override {
        if (spriteQuieto == nullptr) return;

        int pantallaX = mundoX - camaraOffsetX;
        int pantallaY = mundoY;

        Rectangle destino(pantallaX, pantallaY, ancho * 2, alto * 2);

        // cuy.png es un sprite quieto unico (no es una hoja de sprites con
        // varias columnas/filas), por eso se dibuja completo, sin recorte.
        g->DrawImage(spriteQuieto, destino);
    }

    property Image^ SpriteQuieto { void set(Image^ value) { spriteQuieto = value; } }
};