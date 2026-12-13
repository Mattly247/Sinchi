#pragma once
#include "Enemigo.h"
#include "Jugador.h"

using namespace System;
using namespace System::Drawing;


public ref class CArariwaArquero : public CEnemigo {
private:
    int timerAnimacion;
    int vida;
    int vidaMax;

    int timerDisparoAutomatico;

    //ANIMACION DE DISPARO 
    bool estaDisparando;
    int timerAnimacionDisparo;
    int indexColumnaDisparo;
    Image^ spriteDisparar;
    static const int COLS_DISPARAR = 13; // shoot_arariwa.png: 13 columnas x 4 filas, 64x64

    // walk_arariwa.png -> 4 filas x 9 columnas, 64x64 (mismo que CArariwa)
    Image^ spriteCaminar;
    static const int COLS_CAMINAR = 9;

public:
    // Ajuste individual a DISTANCIA_OBJETIVO_ARQUERO: en vez de que los
    // 2 arqueros mantengan EXACTAMENTE la misma distancia de Kusi en X
    // (lo que los hacia terminar en el mismo punto con el tiempo), cada
    // uno suma/resta este offset a la distancia base, quedando uno mas
    // cerca y el otro mas lejos.
    int offsetDistanciaX;

    CArariwaArquero(int x, int y, int offsetDistanciaX)
        : CEnemigo(x, y, SPRITE_ANCHO, SPRITE_ALTO, DANO_FLECHA_ARARIWA, VELOCIDAD_ARARIWA) {

        this->timerAnimacion = 0;
        this->vida = VIDA_ARARIWA;
        this->vidaMax = VIDA_ARARIWA;
        this->timerDisparoAutomatico = 0;
        this->offsetDistanciaX = offsetDistanciaX;

        this->estaDisparando = false;
        this->timerAnimacionDisparo = 0;
        this->indexColumnaDisparo = 0;
        this->spriteDisparar = nullptr;

        this->indexFila = 2; // Abajo por defecto
        this->indexColumna = 0;
        this->maxColumnas = COLS_CAMINAR;

        this->spriteCaminar = nullptr;
    }

    // Sobrecarga de 2 parametros (sin offsetDistanciaX, queda en 0). La
    // usan los Arqueros invocados por el Sacerdote en el Nivel 3, que no
    // necesitan mantener una distancia distinta entre ellos (son guardianes
    // temporales, no la oleada del Nivel 2).
    CArariwaArquero(int x, int y)
        : CEnemigo(x, y, SPRITE_ANCHO, SPRITE_ALTO, DANO_FLECHA_ARARIWA, VELOCIDAD_ARARIWA) {

        this->timerAnimacion = 0;
        this->vida = VIDA_ARARIWA;
        this->vidaMax = VIDA_ARARIWA;
        this->timerDisparoAutomatico = 0;
        this->offsetDistanciaX = 0;

        this->estaDisparando = false;
        this->timerAnimacionDisparo = 0;
        this->indexColumnaDisparo = 0;
        this->spriteDisparar = nullptr;

        this->indexFila = 2; // Abajo por defecto
        this->indexColumna = 0;
        this->maxColumnas = COLS_CAMINAR;

        this->spriteCaminar = nullptr;
    }

    // Recibe dano de la huaraca o el golpe de Kusi. Si la vida llega a 0,
    // se desactiva (activo = false, heredado de CEntidad).
    void recibirDano(int cantidad) {
        if (!activo) return;

        vida -= cantidad;
        if (vida <= 0) {
            vida = 0;
            activo = false;
        }
    }

    property int Vida{ int get() { return vida; } }
    property int VidaMax{ int get() { return vidaMax; } }

        // Sin uso: se mantiene vacio para cumplir con el metodo virtual puro de CEnemigo.
        virtual void patrullar() override {}

    // En X: se acerca SOLO si esta mas lejos que su PROPIA distancia
    // objetivo (DISTANCIA_OBJETIVO_ARQUERO + offsetDistanciaX); asi cada
    // arquero se queda a una distancia distinta de Kusi, nunca en el
    // mismo punto exacto. En Y: sigue la Y exacta de Kusi.
    void perseguir(int objetivoX, int objetivoY) override {
        if (!activo || estaDisparando) return;

        int distanciaObjetivoPropia = DISTANCIA_OBJETIVO_ARQUERO + offsetDistanciaX;

        int dx = objetivoX - mundoX;
        int dy = objetivoY - mundoY;

        bool seMovioEnX = false;
        if (Math::Abs(dx) > distanciaObjetivoPropia) {
            if (dx > 0 && mundoX + velocidad + ancho <= MAPA2_ANCHO) { mundoX += velocidad; seMovioEnX = true; }
            else if (dx < 0 && mundoX - velocidad >= 0) { mundoX -= velocidad; seMovioEnX = true; }
        }

        bool seMovioEnY = false;
        if (Math::Abs(dy) > velocidad) {
            if (dy > 0 && mundoY + velocidad + alto <= NIVEL2_LIMITE_Y_ABAJO) { mundoY += velocidad; seMovioEnY = true; }
            else if (dy < 0 && mundoY - velocidad >= NIVEL2_LIMITE_Y_ARRIBA) { mundoY -= velocidad; seMovioEnY = true; }
        }

        if (seMovioEnX) {
            indexFila = (dx > 0) ? 3 : 1; // Derecha / Izquierda
        }
        else if (seMovioEnY) {
            indexFila = (dy > 0) ? 2 : 0; // Abajo / Arriba
        }

        if (seMovioEnX || seMovioEnY) animar();
    }

    // Se llama cada frame desde el GameManager2, pasando la posicion
    // actual de Kusi (necesaria para fijar la fila correcta al disparar).
    // Cuenta hasta FRAMES_DISPARO_ARQUERO y arranca el disparo al llegar.
    void ActualizarTimerDisparo(int jugadorX, int jugadorY) {
        if (!activo || estaDisparando) return;

        timerDisparoAutomatico++;
        if (timerDisparoAutomatico >= FRAMES_DISPARO_ARQUERO) {
            timerDisparoAutomatico = 0;
            IniciarDisparo(jugadorX, jugadorY);
        }
    }

    // jugadorX/jugadorY se usan para fijar indexFila ANTES de disparar,
    // usando las 4 filas reales de shoot_arariwa.png (no solo 2 como el
    // Sacerdote), igual criterio que CChasqui: el eje dominante decide
    // la fila.
    void IniciarDisparo(int jugadorX, int jugadorY) {
        if (!activo || estaDisparando) return;

        int dx = jugadorX - mundoX;
        int dy = jugadorY - mundoY;

        if (Math::Abs(dx) >= Math::Abs(dy)) {
            indexFila = (dx > 0) ? 3 : 1; // Derecha / Izquierda
        }
        else {
            indexFila = (dy > 0) ? 2 : 0; // Abajo / Arriba
        }

        estaDisparando = true;
        timerAnimacionDisparo = 0;
        indexColumnaDisparo = 0;
    }

    // Se llama cada frame desde el GameManager2 mientras estaDisparando.
    // Devuelve true SOLO en el frame exacto en que la animacion completa
    // termino (13 columnas), momento en el que recien se crea la flecha.
    bool ActualizarDisparo() {
        if (!activo || !estaDisparando) return false;

        timerAnimacionDisparo++;
        if (timerAnimacionDisparo >= 3) {
            timerAnimacionDisparo = 0;
            indexColumnaDisparo++;

            if (indexColumnaDisparo >= COLS_DISPARAR) {
                estaDisparando = false;
                indexColumnaDisparo = 0;
                return true;
            }
        }
        return false;
    }

    property bool EstaDisparando{ bool get() { return estaDisparando; } }
    property int IndexFila{ int get() { return indexFila; } }

        virtual void mover() override {
        // La logica real esta en perseguir(), llamada desde el GameManager2
    }

    void animar() {
        timerAnimacion++;
        if (timerAnimacion >= 4) {
            indexColumna = (indexColumna + 1) % maxColumnas;
            timerAnimacion = 0;
        }
    }

    virtual void dibujar(Graphics^ g, int camaraOffsetX) override {
        if (!activo) return;

        int pantallaX = mundoX - camaraOffsetX;
        int pantallaY = mundoY;

        //  Barra de vida arriba del sprite (mismo estilo que el Arariwa normal) 
        int anchoBarra = ancho * 2;
        int altoBarra = 6;
        int yBarra = pantallaY - altoBarra - 4;

        SolidBrush^ brFondoBarra = gcnew SolidBrush(Color::FromArgb(180, 0, 0, 0));
        g->FillRectangle(brFondoBarra, pantallaX, yBarra, anchoBarra, altoBarra);
        delete brFondoBarra;

        float pctVida = (float)vida / (float)vidaMax;
        if (pctVida < 0) pctVida = 0;
        SolidBrush^ brVida = gcnew SolidBrush(Color::FromArgb(255, 220, 70, 55));
        g->FillRectangle(brVida, pantallaX, yBarra, (int)(anchoBarra * pctVida), altoBarra);
        delete brVida;

        Pen^ penBordeBarra = gcnew Pen(Color::FromArgb(200, 0, 0, 0), 1);
        g->DrawRectangle(penBordeBarra, pantallaX, yBarra, anchoBarra, altoBarra);
        delete penBordeBarra;

        Image^ spriteActivo = estaDisparando ? spriteDisparar : spriteCaminar;
        int columnasSprite = estaDisparando ? COLS_DISPARAR : COLS_CAMINAR;
        int colDibujo = estaDisparando ? indexColumnaDisparo : indexColumna;

        if (spriteActivo == nullptr) return;
        if (colDibujo >= columnasSprite) colDibujo = 0;

        int sourceX = colDibujo * ancho;
        int sourceY = indexFila * alto;
        Rectangle corteSource = Rectangle(sourceX, sourceY, ancho, alto);

        Rectangle destinoPantalla = Rectangle(pantallaX, pantallaY, ancho * 2, alto * 2);

        g->DrawImage(spriteActivo, destinoPantalla, corteSource, GraphicsUnit::Pixel);
    }

    property Image^ SpriteCaminar{ void set(Image ^ value) { spriteCaminar = value; } }
    property Image^ SpriteDisparar{ void set(Image ^ value) { spriteDisparar = value; } }
};