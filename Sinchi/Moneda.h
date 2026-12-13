#pragma once
#include "Entidad.h"

using namespace System;
using namespace System::Drawing;

// ============================================================
//  CMoneda
//  Item recolectable distribuido por el mapa del Nivel 1.
//  No se mueve, no tiene vida: hereda directo de CEntidad igual
//  que CCamayoc. Al chocar con Kusi, se desactiva (activo = false)
//  y el GameManager suma su valor al contador de monedas.
// ============================================================
public ref class CMoneda : public CEntidad {
private:
    Image^ sprite;

public:
    CMoneda(int x, int y) : CEntidad(x, y, 32, 32) {
        // Tamano logico 32x32. Se dibuja al doble (64x64 en pantalla,
        // igual patron que Jugador/Hermana/Chasqui/Camayoc) para que se
        // vea claramente y su hitbox (que tambien usa ancho*2 segun
        // CEntidad::getHitbox) coincida exactamente con lo dibujado.
        sprite = nullptr;
    }

    virtual void mover() override {}

    virtual void dibujar(Graphics^ g, int camaraOffsetX) override {
        if (!activo || sprite == nullptr) return;

        int pantallaX = mundoX - camaraOffsetX;
        int pantallaY = mundoY;

        g->DrawImage(sprite, pantallaX, pantallaY, ancho * 2, alto * 2);
    }

    // Si Kusi choca con esta moneda y todavia esta activa, se recolecta:
    // se desactiva (deja de dibujarse y de chocar) y devuelve true para
    // que el GameManager sume VALOR_MONEDA al contador.
    bool intentarRecolectar(Rectangle hitboxJugador) {
        if (!activo) return false;
        if (!getHitbox().IntersectsWith(hitboxJugador)) return false;

        activo = false;
        return true;
    }

    property Image^ Sprite { void set(Image^ value) { sprite = value; } }
};