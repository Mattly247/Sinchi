#pragma once
#include "Enemigo.h"
#include "Jugador.h"

using namespace System;
using namespace System::Drawing;

// ============================================================
//  CSacerdote
//  Enemigo del Nivel 3 (Willaq Umu). Mantiene una DISTANCIA
//  OBJETIVO de Kusi en X (DISTANCIA_OBJETIVO_SACERDOTE, 50px): si
//  esta mas lejos que eso, se acerca; si ya esta dentro del rango,
//  no se sigue moviendo en X. En Y siempre sigue a Kusi (para
//  quedar a su misma altura).
//
//  Cada FRAMES_DISPARO_SACERDOTE (3 segundos, provisional) dispara
//  automaticamente: se congela, reproduce shoot_sacerdote.png una
//  vez, y al terminar el GameManager3 crea un proyectil hacia Kusi.
//
//  Tiene vida propia (VIDA_SACERDOTE): recibe dano de la huaraca y
//  del golpe cuerpo a cuerpo de Kusi, igual que el Arariwa.
// ============================================================
public ref class CSacerdote : public CEnemigo {
private:
    int timerAnimacion;
    int vida;
    int vidaMax;

    // Timer del disparo automatico (cuenta hasta FRAMES_DISPARO_SACERDOTE
    // y se reinicia). Distinto del timer de la ANIMACION del disparo.
    int timerDisparoAutomatico;

    // --- ANIMACION DE DISPARO ---
    bool estaDisparando;
    int timerAnimacionDisparo;
    int indexColumnaDisparo;
    Image^ spriteDisparar;
    static const int COLS_DISPARAR = 13; // shoot_sacerdote.png: 13 columnas x 4 filas, 64x64

    // walk_sacerdote.png -> 4 filas x 9 columnas, 64x64
    Image^ spriteCaminar;
    static const int COLS_CAMINAR = 9;

    // --- ATAQUE ESPECIAL: EMBESTIDA ---
    // Cada FRAMES_EMBESTIDA_SACERDOTE, el Sacerdote corre a gran
    // velocidad hasta la posicion de Kusi y un poco mas alla, quedando
    // del lado OPUESTO de donde partio. Mientras estaEmbistiendo, el
    // comportamiento normal de perseguir() se ignora por completo.
    bool estaEmbistiendo;
    int objetivoEmbestidaX;
    int timerEmbestidaAutomatica;
    bool embestidaTerminoEsteFrame; // flag que consume GameManager3 UNA vez

    // embestida_sacerdote.png -> 13 columnas x 4 filas, 64x64. Solo se
    // usan la fila 1 (indice 1, Izquierda) y la fila 3 (indice 3,
    // Derecha), segun hacia donde este embistiendo. Usa su PROPIO
    // indice de columna, separado del de caminar/disparar.
    Image^ spriteEmbestida;
    int indexColumnaEmbestida;
    int timerAnimacionEmbestida;
    static const int COLS_EMBESTIDA = 13;

public:
    CSacerdote(int x, int y)
        : CEnemigo(x, y, SPRITE_ANCHO, SPRITE_ALTO, DANO_SACERDOTE, VELOCIDAD_SACERDOTE) {

        this->timerAnimacion = 0;
        this->vida = VIDA_SACERDOTE;
        this->vidaMax = VIDA_SACERDOTE;
        this->timerDisparoAutomatico = 0;

        this->estaDisparando = false;
        this->timerAnimacionDisparo = 0;
        this->indexColumnaDisparo = 0;
        this->spriteDisparar = nullptr;

        this->indexFila = 2; // Abajo por defecto
        this->indexColumna = 0;
        this->maxColumnas = COLS_CAMINAR;

        this->spriteCaminar = nullptr;

        this->estaEmbistiendo = false;
        this->objetivoEmbestidaX = x;
        this->timerEmbestidaAutomatica = 0;
        this->embestidaTerminoEsteFrame = false;

        this->spriteEmbestida = nullptr;
        this->indexColumnaEmbestida = 0;
        this->timerAnimacionEmbestida = 0;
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

    property int Vida { int get() { return vida; } }
    property int VidaMax { int get() { return vidaMax; } }

    // Sin uso: se mantiene vacio para cumplir con el metodo virtual puro de CEnemigo.
    virtual void patrullar() override {}

    // En X: se acerca SOLO si esta mas lejos que DISTANCIA_OBJETIVO_SACERDOTE
    // de Kusi; si ya esta dentro del rango, no se mueve mas en X (se queda
    // ahi, listo para disparar). En Y: siempre sigue a Kusi. Si esta
    // embistiendo, este comportamiento normal se ignora por completo
    // (ver ActualizarEmbestida).
    void perseguir(int objetivoX, int objetivoY) override {
        if (!activo || estaDisparando) return;

        if (estaEmbistiendo) {
            ActualizarEmbestida();
            return;
        }

        int dx = objetivoX - mundoX;
        int dy = objetivoY - mundoY;

        bool seMovioEnX = false;

        if (Math::Abs(dx) >
            DISTANCIA_OBJETIVO_SACERDOTE) {

            if (dx > 0 &&
                mundoX + velocidad + ancho
                <= MAPA3_ANCHO) {

                mundoX += velocidad;
                seMovioEnX = true;
            }
            else if (dx < 0 &&
                mundoX - velocidad >= 0) {

                mundoX -= velocidad;
                seMovioEnX = true;
            }
        }

        bool seMovioEnY = false;

        if (Math::Abs(dy) > velocidad) {
            if (dy > 0) {
                mundoY += velocidad;
                seMovioEnY = true;
            }
            else if (dy < 0) {
                mundoY -= velocidad;
                seMovioEnY = true;
            }
        }

        if (seMovioEnX) {
            indexFila = (dx > 0) ? 3 : 1;
        }
        else if (seMovioEnY) {
            indexFila = (dy > 0) ? 2 : 0;
        }

        if (seMovioEnX || seMovioEnY) {
            animar();
        }
    }

    // Se llama cada frame desde el GameManager3, pasando la posicion X
    // actual de Kusi (necesaria para saber hacia que lado mirar al
    // disparar). Cuenta hasta FRAMES_DISPARO_SACERDOTE y devuelve true
    // SOLO en el frame exacto en que toca disparar.
    bool ActualizarTimerDisparo(int jugadorX) {
        if (!activo || estaDisparando || estaEmbistiendo) return false;

        timerDisparoAutomatico++;
        if (timerDisparoAutomatico >= FRAMES_DISPARO_SACERDOTE) {
            timerDisparoAutomatico = 0;
            IniciarDisparo(jugadorX);
        }
        return false;
    }

    // Se llama cada frame desde el GameManager3 con la posicion X actual
    // de Kusi. Cuenta hasta FRAMES_EMBESTIDA_SACERDOTE y, al llegar,
    // arranca la embestida (ver IniciarEmbestida). No hace nada si ya
    // esta disparando o embistiendo.
    void ActualizarTimerEmbestida(int jugadorX) {
        if (!activo || estaDisparando || estaEmbistiendo) return;

        timerEmbestidaAutomatica++;
        if (timerEmbestidaAutomatica >= FRAMES_EMBESTIDA_SACERDOTE) {
            timerEmbestidaAutomatica = 0;
            IniciarEmbestida(jugadorX);
        }
    }

    // Calcula el punto de destino de la embestida: la posicion de Kusi
    // MAS ALLA en la misma direccion en la que el Sacerdote ya se estaba
    // acercando, de forma que termina pasando de largo y quedando del
    // lado OPUESTO de donde partio.
    void IniciarEmbestida(int jugadorX) {
        if (!activo || estaDisparando || estaEmbistiendo) return;

        int direccion = (mundoX > jugadorX) ? -1 : 1;
        int destino = jugadorX + direccion * DISTANCIA_EMBESTIDA_OVERSHOOT;

        if (destino < 0) destino = 0;
        if (destino + ancho > MAPA3_ANCHO) destino = MAPA3_ANCHO - ancho;

        objetivoEmbestidaX = destino;
        estaEmbistiendo = true;
        indexColumnaEmbestida = 0;
        timerAnimacionEmbestida = 0;
    }

    // Mueve al Sacerdote a VELOCIDAD_EMBESTIDA_SACERDOTE (mucho mas
    // rapido que el movimiento normal) hacia objetivoEmbestidaX. Al
    // llegar, marca embestidaTerminoEsteFrame en true por UN frame, para
    // que el GameManager3 dispare el ataque desde la nueva posicion.
    // Usa su PROPIO indice de columna (indexColumnaEmbestida), separado
    // del de caminar, ya que embestida_sacerdote.png es un sprite distinto.
    void ActualizarEmbestida() {
        int distanciaRestante = objetivoEmbestidaX - mundoX;

        if (Math::Abs(distanciaRestante) <= VELOCIDAD_EMBESTIDA_SACERDOTE) {
            mundoX = objetivoEmbestidaX;
            estaEmbistiendo = false;
            embestidaTerminoEsteFrame = true;
        }
        else {
            int direccion = (distanciaRestante > 0) ? 1 : -1;
            mundoX += direccion * VELOCIDAD_EMBESTIDA_SACERDOTE;
            indexFila = (direccion > 0) ? 3 : 1; // Derecha / Izquierda

            timerAnimacionEmbestida++;
            if (timerAnimacionEmbestida >= 3) {
                timerAnimacionEmbestida = 0;
                indexColumnaEmbestida = (indexColumnaEmbestida + 1) % COLS_EMBESTIDA;
            }
        }
    }

    // El GameManager3 llama esto UNA vez por frame para saber si la
    // embestida acaba de terminar. El flag se consume (vuelve a false)
    // al leerlo, para que no se dispare el ataque mas de una vez.
    bool ConsumirEmbestidaTerminada() {
        if (embestidaTerminoEsteFrame) {
            embestidaTerminoEsteFrame = false;
            return true;
        }
        return false;
    }

    property bool EstaEmbistiendo { bool get() { return estaEmbistiendo; } }

    // jugadorX se usa para fijar indexFila ANTES de disparar (1=Izquierda,
    // 3=Derecha), ya que shoot_sacerdote.png solo tiene dibujo real en
    // esas 2 filas. Sin esto, indexFila podia haber quedado en Arriba/Abajo
    // por el ultimo movimiento vertical, y el disparo siempre se veia
    // igual (fila fija) sin importar hacia donde estuviera Kusi.
    void IniciarDisparo(int jugadorX) {
        if (activo && !estaDisparando) {
            indexFila = (jugadorX < mundoX) ? 1 : 3; // Izquierda / Derecha
            estaDisparando = true;
            timerAnimacionDisparo = 0;
            indexColumnaDisparo = 0;
        }
    }

    // Se llama cada frame desde el GameManager3 mientras estaDisparando.
    // Devuelve true SOLO en el frame exacto en que la animacion completa
    // termino (13 columnas), momento en el que recien se crea la piedra.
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

    property bool EstaDisparando { bool get() { return estaDisparando; } }

    virtual void mover() override {
        // La logica real esta en perseguir(), llamada desde el GameManager3
    }

    void animar() {
        timerAnimacion++;
        if (timerAnimacion >= 6) {
            indexColumna = (indexColumna + 1) % maxColumnas;
            timerAnimacion = 0;
        }
    }

    virtual void dibujar(Graphics^ g, int camaraOffsetX) override {
        if (!activo) return;

        int pantallaX = mundoX - camaraOffsetX;
        int pantallaY = mundoY;

        //  Barra de vida arriba del sprite (mismo estilo que el Arariwa) 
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

        Image^ spriteActivo;
        int columnasSprite;
        int colDibujo;
        int filaDibujo;

        if (estaEmbistiendo) {
            // embestida_sacerdote.png: 13 columnas x 4 filas, pero SOLO se
            // usan la fila 2 (indice 1, Izquierda) y la fila 4 (indice 3,
            // Derecha) — indexFila durante la embestida solo toma esos 2
            // valores (ver ActualizarEmbestida), asi que se usa directo.
            spriteActivo = spriteEmbestida;
            columnasSprite = COLS_EMBESTIDA;
            colDibujo = indexColumnaEmbestida;
            filaDibujo = indexFila;
        }
        else if (estaDisparando) {
            spriteActivo = spriteDisparar;
            columnasSprite = COLS_DISPARAR;
            colDibujo = indexColumnaDisparo;
            // shoot_sacerdote.png solo tiene dibujo real en fila 2
            // (Izquierda, indice 1) y fila 4 (Derecha, indice 3).
            // indexFila ya fue fijado en IniciarDisparo() segun hacia
            // donde estaba Kusi, asi que se usa directo (igual que la
            // embestida), en vez de una fila fija.
            filaDibujo = indexFila;
        }
        else {
            spriteActivo = spriteCaminar;
            columnasSprite = COLS_CAMINAR;
            colDibujo = indexColumna;
            filaDibujo = indexFila;
        }

        if (spriteActivo == nullptr) return;
        if (colDibujo >= columnasSprite) colDibujo = 0;

        int sourceX = colDibujo * ancho;
        int sourceY = filaDibujo * alto;
        Rectangle corteSource = Rectangle(sourceX, sourceY, ancho, alto);

        Rectangle destinoPantalla = Rectangle(pantallaX, pantallaY, ancho * 2, alto * 2);

        g->DrawImage(spriteActivo, destinoPantalla, corteSource, GraphicsUnit::Pixel);
    }

    property Image^ SpriteCaminar { void set(Image^ value) { spriteCaminar = value; } }
    property Image^ SpriteDisparar { void set(Image^ value) { spriteDisparar = value; } }
    property Image^ SpriteEmbestida { void set(Image^ value) { spriteEmbestida = value; } }
};