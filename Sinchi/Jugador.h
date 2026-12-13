#pragma once

#include "Personaje.h"
#include "MapaNivel1.h"
#include "EfectoEmbestidaKusi.h"

using namespace System;
using namespace System::Windows::Forms;
using namespace System::Drawing;

public ref class CJugador : public CPersonaje {
private:
    int timerAnimacion;

    // Variables de control para la fisica del Salto Top-Down
    bool estaSaltando;
    float velocidadSaltoY;    // Fuerza del impulso e impacto de la gravedad
    int desplazamientoSaltoY; // Pixeles que se eleva visualmente el personaje

    // Estado interno para saber si esta corriendo o caminando
    bool corriendo;

    // Kusi NO tiene huaraca al inicio del Nivel 1: debe comprarla en la
    // tienda del Camayoc para poder atacar a distancia mas adelante.
    bool tieneHuaraca;

    // Golpe cuerpo a cuerpo: a diferencia de la huaraca, NO se compra con
    // monedas, se desbloquea GRATIS apenas Kusi llega a la zona segura del
    // Camayoc (ver GameManager.h).
    bool tieneGolpe;

    // --- ANIMACION DE DISPARO (huaraca) ---
    // shoot.png es la animacion de Kusi LANZANDO la huaraca (su brazo
    // moviendose), NO el proyectil en si. Mientras estaDisparando esta
    // activo, Kusi se queda quieto (no se mueve) reproduciendo esta
    // animacion una sola vez; al llegar al ultimo frame, el GameManager
    // detecta que termino (ver ActualizarDisparo) y ahi recien crea la
    // piedra que vuela.
    bool estaDisparando;
    int timerAnimacionDisparo;
    int indexColumnaDisparo;
    Image^ spriteDisparar;
    static const int COLS_DISPARAR = 13; // shoot.png: 13 columnas x 4 filas, 64x64

    // --- ANIMACION DE GOLPE (puno, cuerpo a cuerpo) ---
    // golpe_kusi.png: 6 columnas x 4 filas, 64x64. Mismo patron que el
    // disparo: Kusi se congela, reproduce la animacion una sola vez, y al
    // terminar el GameManager decide que hacer (por ahora nada, no hay
    // enemigos con vida en este nivel todavia).
    bool estaGolpeando;
    int timerAnimacionGolpe;
    int indexColumnaGolpe;
    Image^ spriteGolpe;
    static const int COLS_GOLPE = 6; // golpe_kusi.png: 6 columnas x 4 filas, 64x64

    // --- EMBESTIDA DE KUSI (Nivel 3) ---
    // embestida_kusi.png: 13 columnas x 4 filas, cuadros de 64x64.
    // La tecla K la inicia desde GameManager3. En los niveles anteriores
    // se conserva el golpe normal mediante IniciarGolpe().
    bool estaEmbistiendo;
    int direccionEmbestidaX;
    int direccionEmbestidaY;
    int distanciaRestanteEmbestida;
    int timerAnimacionEmbestida;
    int indexColumnaEmbestida;
    Image^ spriteEmbestida;
    static const int COLS_EMBESTIDA = 13;

    // Cooldown de la embestida: cuenta hacia atras desde
    // FRAMES_COOLDOWN_EMBESTIDA_KUSI apenas se usa, y hay que esperar a
    // que llegue a 0 para poder volver a embestir. Se decrementa siempre
    // (incluso mientras Kusi esta quieto o haciendo otra accion), en el
    // primer renglon de mover().
    int cooldownEmbestida;

    // --- EFECTO DE ENERGIA DURANTE LA EMBESTIDA ---
    // Se administra desde una biblioteca independiente para mantener
    // separadas la logica del jugador y la animacion del remolino.
    CEfectoEmbestidaKusi^ efectoEmbestida;

    // walk_kusi.png  -> 4 filas x 9 columnas, frames 64x64
    // run_kusi.png   -> 4 filas x 8 columnas, frames 64x64
    // jump_kusi.png  -> 1 fila  x 5 columnas, frames 64x64
    Image^ spriteCaminar;
    Image^ spriteCorrer;
    Image^ spriteSaltar;

    static const int COLS_CAMINAR = 9;
    static const int COLS_CORRER = 8;
    static const int COLS_SALTAR = 5;

public:
    CJugador(int x, int y)
        : CPersonaje(x, y, SPRITE_ANCHO, SPRITE_ALTO, VIDA_MAX, VELOCIDAD_JUGADOR) {

        this->timerAnimacion = 0;
        this->corriendo = false;
        this->tieneHuaraca = false;
        this->tieneGolpe = false;

        this->estaDisparando = false;
        this->timerAnimacionDisparo = 0;
        this->indexColumnaDisparo = 0;
        this->spriteDisparar = nullptr;

        this->estaGolpeando = false;
        this->timerAnimacionGolpe = 0;
        this->indexColumnaGolpe = 0;
        this->spriteGolpe = nullptr;

        this->estaEmbistiendo = false;
        this->direccionEmbestidaX = 0;
        this->direccionEmbestidaY = 0;
        this->distanciaRestanteEmbestida = 0;
        this->timerAnimacionEmbestida = 0;
        this->indexColumnaEmbestida = 0;
        this->spriteEmbestida = nullptr;
        this->cooldownEmbestida = 0;

        this->efectoEmbestida = gcnew CEfectoEmbestidaKusi();

        this->estaSaltando = false;
        this->velocidadSaltoY = 0.0f;
        this->desplazamientoSaltoY = 0;

        // 0: Arriba, 1: Izquierda, 2: Abajo, 3: Derecha (ver switch en mover())
        this->indexFila = 2;
        this->indexColumna = 0;
        this->maxColumnas = COLS_CAMINAR;

        this->spriteCaminar = nullptr;
        this->spriteCorrer = nullptr;
        this->spriteSaltar = nullptr;
    }

    // mapaActual se usa para preguntar si la siguiente posicion choca con un
    // limite de montana (zona bloqueada) o una trampa. Si es nullptr, no se
    // valida nada (compatibilidad por si se llama sin mapa en pruebas sueltas).
    void mover(array<bool>^ teclas, MapaNivel1^ mapaActual) {
        // El cooldown de la embestida baja SIEMPRE, sin importar que este
        // haciendo Kusi en ese momento (incluso mientras dispara, golpea,
        // o esta en medio de la propia embestida).
        if (cooldownEmbestida > 0) cooldownEmbestida--;

        // Mientras dispara la huaraca O golpea, Kusi se queda completamente
        // quieto reproduciendo esa animacion (no procesa movimiento ni
        // cambia de direccion). El GameManager avanza esas animaciones
        // aparte, llamando a ActualizarDisparo()/ActualizarGolpe() cada frame.
        if (estaDisparando || estaGolpeando || estaEmbistiendo) return;

        // --- CORRER: ahora es "mantener presionado", no toggle ---
        // Mientras Shift este abajo, corriendo = true. Al soltarlo, vuelve a caminar.
        this->corriendo = teclas[(int)Keys::ShiftKey];

        int velocidadActual = this->corriendo ? VELOCIDAD_CORRER : VELOCIDAD_JUGADOR;

        int dx = 0;
        int dy = 0;
        Direccion direccionActual = Direccion::Ninguna;

        // --- MOVIMIENTO WASD ---
        if (teclas[(int)Keys::W] || teclas[(int)Keys::Up]) {
            dy = -velocidadActual;
            direccionActual = Direccion::Arriba;
        }
        else if (teclas[(int)Keys::S] || teclas[(int)Keys::Down]) {
            dy = velocidadActual;
            direccionActual = Direccion::Abajo;
        }
        else if (teclas[(int)Keys::A] || teclas[(int)Keys::Left]) {
            dx = -velocidadActual;
            direccionActual = Direccion::Izquierda;
        }
        else if (teclas[(int)Keys::D] || teclas[(int)Keys::Right]) {
            dx = velocidadActual;
            direccionActual = Direccion::Derecha;
        }

        // --- SALTO (Espacio) ---
        if (teclas[(int)Keys::Space] && !estaSaltando) {
            estaSaltando = true;
            velocidadSaltoY = -12.0f;
        }

        // --- FISICA DEL SALTO (parabola visual) ---
        if (estaSaltando) {
            this->maxColumnas = COLS_SALTAR;

            desplazamientoSaltoY += (int)velocidadSaltoY;
            velocidadSaltoY += 0.8f; // gravedad simulada

            if (desplazamientoSaltoY >= 0) {
                desplazamientoSaltoY = 0;
                estaSaltando = false;
                velocidadSaltoY = 0.0f;
                this->maxColumnas = corriendo ? COLS_CORRER : COLS_CAMINAR;

                // Al aterrizar, si el salto lo dejo DENTRO de una zona
                // bloqueada (limite de montana, grieta, o el puesto del
                // Camayoc), se le empuja hacia el lado MAS CERCANO para
                // sacarlo limpio: prueba arriba, abajo, izquierda y
                // derecha por separado, y usa la direccion que necesito
                // menos pasos para salir de la zona. Asi se siente como
                // un rechazo realista (como si la pared/grieta lo
                // empujara hacia el borde mas proximo), en vez de
                // siempre empujarlo hacia abajo sin importar la forma
                // o el tamano de la zona bloqueada.
                if (mapaActual != nullptr) {
                    Rectangle cajaActual(mundoX, mundoY, ancho, alto);
                    if (mapaActual->hayColisionMovimiento(cajaActual, estaSaltando)) {
                        EmpujarFueraDeZonaBloqueada(mapaActual);
                    }
                }
            }
        }

        // --- FILA DEL SPRITE SHEET SEGUN DIRECCION ---
        switch (direccionActual) {
        case Direccion::Abajo:     indexFila = 2; break;
        case Direccion::Izquierda: indexFila = 1; break;
        case Direccion::Derecha:   indexFila = 3; break;
        case Direccion::Arriba:    indexFila = 0; break;
        case Direccion::Ninguna:
            if (!estaSaltando) indexColumna = 0;
            break;
        }

        // --- ACTUALIZAR COORDENADAS ABSOLUTAS EN EL MAPA ---
        if (direccionActual != Direccion::Ninguna) {
            // Se valida cada eje por separado (X y luego Y) para que, si chocas
            // con un limite de montana en diagonal, puedas seguir deslizandote
            // en el otro eje en vez de quedar totalmente pegado.

            // --- Eje X ---
            int nuevoX = mundoX + dx;
            bool dentroMapaX = (nuevoX >= 0 && nuevoX + ancho <= MAPA_ANCHO);
            bool bloqueadoX = false;
            // Mientras esta saltando (en el aire), el limite de montana no bloquea:
            // puede "volar" momentaneamente sobre el. Al aterrizar se corrige (ver mas abajo).
            if (dentroMapaX && !estaSaltando && mapaActual != nullptr) {
                Rectangle cajaX(nuevoX, mundoY, ancho, alto);
                bloqueadoX = mapaActual->hayColisionMovimiento(cajaX, estaSaltando);
            }
            if (dentroMapaX && !bloqueadoX) mundoX = nuevoX;

            // --- Eje Y ---
            int nuevoY = mundoY + dy;
            bool dentroMapaY = (nuevoY >= 0 && nuevoY + alto <= MAPA_ALTO);
            bool bloqueadoY = false;
            if (dentroMapaY && !estaSaltando && mapaActual != nullptr) {
                Rectangle cajaY(mundoX, nuevoY, ancho, alto);
                bloqueadoY = mapaActual->hayColisionMovimiento(cajaY, estaSaltando);
            }
            if (dentroMapaY && !bloqueadoY) mundoY = nuevoY;

            if (!estaSaltando) this->maxColumnas = corriendo ? COLS_CORRER : COLS_CAMINAR;

            timerAnimacion++;
            if (timerAnimacion >= 2) {
                indexColumna = (indexColumna + 1) % maxColumnas;
                timerAnimacion = 0;
            }
        }
        else if (estaSaltando) {
            timerAnimacion++;
            if (timerAnimacion >= 5) {
                indexColumna = (indexColumna + 1) % maxColumnas;
                timerAnimacion = 0;
            }
        }

        // --- INMUNIDAD POR DANO ---
        if (esInmune) {
            timerInmunidad--;
            if (timerInmunidad <= 0) esInmune = false;
        }
    }

    // Cuenta cuantos pasos de 4px se necesitan en una direccion (dx, dy)
    // para que (mundoX, mundoY) deje de chocar con una zona bloqueada.
    // Devuelve un numero grande (9999) si no se logra salir dentro del
    // limite de busqueda (200px), para descartar esa direccion como opcion.
    int ContarPasosParaSalir(MapaNivel1^ mapaActual, int dx, int dy) {
        int pasos = 0;
        int xPrueba = mundoX;
        int yPrueba = mundoY;
        int maximoPasos = 50; // 50 pasos * 4px = 200px de busqueda maxima

        while (pasos < maximoPasos) {
            Rectangle caja(xPrueba, yPrueba, ancho, alto);

            // Verifica si esa posici?n ya est? libre para caminar
            if (!mapaActual->hayColisionMovimiento(caja, false)) {
                return pasos; // ya sali? de la zona bloqueada
            }

            xPrueba += dx;
            yPrueba += dy;
            pasos++;
        }
        return 9999; // no se pudo salir en esa direccion dentro del limite
    }

    // Al aterrizar dentro de una zona bloqueada, prueba SOLO las 2
    // direcciones laterales (izquierda, derecha) y empuja a Kusi hacia
    // la que necesito MENOS pasos para salir limpio. No se prueba
    // arriba/abajo: si una grieta es muy alta y angosta, empujar
    // verticalmente puede "salir" de la zona bloqueada pero dejar a
    // Kusi hundido muy abajo del mapa (fuera del area jugable normal),
    // que es justo el bug que esto evita. Lateral siempre devuelve a
    // una posicion sobre el mismo nivel de piso donde estaba parado.
    void EmpujarFueraDeZonaBloqueada(MapaNivel1^ mapaActual) {
        int pasosIzquierda = ContarPasosParaSalir(mapaActual, -4, 0);
        int pasosDerecha = ContarPasosParaSalir(mapaActual, 4, 0);

        int minimo = Math::Min(pasosIzquierda, pasosDerecha);

        // Si ninguna direccion logro salir dentro del limite de busqueda,
        // no se mueve (evita comportamiento raro en un caso extremo).
        if (minimo >= 9999) return;

        if (minimo == pasosIzquierda) mundoX -= minimo * 4;
        else                            mundoX += minimo * 4;
    }

    virtual void mover() override {}

    virtual void recibirDano(int cantidad) override {
        // En el aire (salto alto) esquiva dano del suelo
        if (estaSaltando && desplazamientoSaltoY < -15) return;

        if (!esInmune) {
            vida -= cantidad;
            if (vida < 0) vida = 0;
            esInmune = true;
            timerInmunidad = FRAMES_INMUNIDAD;
        }
    }

    void comerCoca() {
        esInmune = true;
        timerInmunidad = FRAMES_INMUNIDAD * 2;
    }

    // Inicia la animacion de lanzar la huaraca (shoot.png). No hace nada
    // si ya esta disparando o si esta en medio de un salto (para no
    // mezclar las dos animaciones).
    void IniciarDisparo() {
        if (!estaDisparando && !estaGolpeando && !estaEmbistiendo && !estaSaltando) {
            estaDisparando = true;
            timerAnimacionDisparo = 0;
            indexColumnaDisparo = 0;
        }
    }

    // Se llama cada frame desde el GameManager mientras estaDisparando.
    // Avanza la animacion de shoot.png; devuelve true SOLO en el frame
    // EXACTO en que corresponde lanzar la piedra segun la fila/direccion
    // actual (el brazo de Kusi ya esta en la posicion correcta del gesto
    // de lanzamiento en ese frame especifico, no al terminar toda la
    // animacion). La animacion sigue reproduciendose hasta el final
    // despues de eso, solo que la piedra ya salio antes.
    //
    // Columnas de lanzamiento por fila (dadas en base 1 por el usuario,
    // convertidas aqui a base 0 para indexColumnaDisparo):
    //   Fila 0 (Arriba)    -> columna 9  (indice 8)
    //   Fila 1 (Izquierda) -> columna 10 (indice 9)
    //   Fila 2 (Abajo)     -> columna 11 (indice 10)
    //   Fila 3 (Derecha)   -> columna 10 (indice 9)
    bool ActualizarDisparo() {
        if (!estaDisparando) return false;

        timerAnimacionDisparo++;
        if (timerAnimacionDisparo >= 3) {
            timerAnimacionDisparo = 0;

            int columnaDeLanzar;
            switch (indexFila) {
            case 0: columnaDeLanzar = 8;  break; // Arriba
            case 1: columnaDeLanzar = 9;  break; // Izquierda
            case 2: columnaDeLanzar = 10; break; // Abajo
            case 3: columnaDeLanzar = 9;  break; // Derecha
            default: columnaDeLanzar = 8; break;
            }

            bool esFrameDeLanzar = (indexColumnaDisparo == columnaDeLanzar);

            indexColumnaDisparo++;

            if (indexColumnaDisparo >= COLS_DISPARAR) {
                estaDisparando = false;
                indexColumnaDisparo = 0;
            }

            return esFrameDeLanzar;
        }
        return false;
    }

    // Inicia la animacion de golpe (golpe_kusi.png). No hace nada si ya
    // esta golpeando, disparando, o en medio de un salto.
    void IniciarGolpe() {
        if (!estaGolpeando && !estaDisparando && !estaEmbistiendo && !estaSaltando) {
            estaGolpeando = true;
            timerAnimacionGolpe = 0;
            indexColumnaGolpe = 0;
        }
    }

    // Se llama cada frame desde el GameManager mientras estaGolpeando.
    // Avanza la animacion de golpe_kusi.png; devuelve true SOLO en el
    // frame exacto en que la animacion completa termino (6 columnas),
    // por si mas adelante se necesita aplicar dano de golpe en ese instante.
    bool ActualizarGolpe() {
        if (!estaGolpeando) return false;

        timerAnimacionGolpe++;
        if (timerAnimacionGolpe >= 3) {
            timerAnimacionGolpe = 0;
            indexColumnaGolpe++;

            if (indexColumnaGolpe >= COLS_GOLPE) {
                estaGolpeando = false;
                indexColumnaGolpe = 0;
                return true; // la animacion termino justo en este frame
            }
        }
        return false;
    }

    // Inicia la embestida en la direccion actual de Kusi. Devuelve true
    // solamente cuando el ataque pudo comenzar (respeta el cooldown).
    bool IniciarEmbestida() {
        if (estaEmbistiendo || estaDisparando || estaGolpeando || estaSaltando || cooldownEmbestida > 0) {
            return false;
        }

        direccionEmbestidaX = 0;
        direccionEmbestidaY = 0;

        switch (indexFila) {
        case 0: direccionEmbestidaY = -1; break; // Arriba
        case 1: direccionEmbestidaX = -1; break; // Izquierda
        case 2: direccionEmbestidaY = 1;  break; // Abajo
        case 3: direccionEmbestidaX = 1;  break; // Derecha
        default: direccionEmbestidaX = 1; break;
        }

        estaEmbistiendo = true;
        corriendo = false;
        distanciaRestanteEmbestida = DISTANCIA_EMBESTIDA_KUSI;
        timerAnimacionEmbestida = 0;
        indexColumnaEmbestida = 0;
        cooldownEmbestida = FRAMES_COOLDOWN_EMBESTIDA_KUSI;

        efectoEmbestida->Iniciar();

        return true;
    }

    // Mueve a Kusi durante la embestida y respeta los limites que entrega
    // GameManager3. Devuelve true en el frame exacto en que termina.
    bool ActualizarEmbestida(int minimoX, int maximoX, int minimoY, int maximoY) {
        if (!estaEmbistiendo) return false;

        int paso = Math::Min(VELOCIDAD_EMBESTIDA_KUSI, distanciaRestanteEmbestida);
        int anteriorX = mundoX;
        int anteriorY = mundoY;

        int nuevoX = mundoX + direccionEmbestidaX * paso;
        int nuevoY = mundoY + direccionEmbestidaY * paso;

        if (nuevoX < minimoX) nuevoX = minimoX;
        if (nuevoX > maximoX) nuevoX = maximoX;
        if (nuevoY < minimoY) nuevoY = minimoY;
        if (nuevoY > maximoY) nuevoY = maximoY;

        mundoX = nuevoX;
        mundoY = nuevoY;

        int distanciaAvanzada =
            Math::Abs(mundoX - anteriorX) +
            Math::Abs(mundoY - anteriorY);

        distanciaRestanteEmbestida -= distanciaAvanzada;
        if (distanciaRestanteEmbestida < 0) distanciaRestanteEmbestida = 0;

        // Un cuadro del personaje por frame. La distancia de 320 px permite
        // mostrar practicamente toda la secuencia de 13 columnas.
        timerAnimacionEmbestida++;
        if (timerAnimacionEmbestida >= 1) {
            timerAnimacionEmbestida = 0;
            if (indexColumnaEmbestida < COLS_EMBESTIDA - 1) {
                indexColumnaEmbestida++;
            }
        }

        // La biblioteca independiente controla sus propios cuadros.
        efectoEmbestida->actualizar();

        bool llegoAlLimite = (distanciaAvanzada == 0);
        bool completoDistancia = (distanciaRestanteEmbestida <= 0);

        if (llegoAlLimite || completoDistancia) {
            estaEmbistiendo = false;
            direccionEmbestidaX = 0;
            direccionEmbestidaY = 0;
            distanciaRestanteEmbestida = 0;
            timerAnimacionEmbestida = 0;
            indexColumnaEmbestida = 0;

            efectoEmbestida->Detener();

            return true;
        }

        return false;
    }

    void interactuar() {}

    virtual void dibujar(Graphics^ g, int camaraOffsetX) override {
        // --- Animacion de embestida del Nivel 3 ---
        if (estaEmbistiendo) {
            int pantallaXEmbestida = mundoX - camaraOffsetX;
            int pantallaYEmbestida = mundoY + desplazamientoSaltoY;

            // El efecto se dibuja primero para quedar detras de Kusi.
            efectoEmbestida->dibujar(
                g,
                mundoX,
                mundoY + desplazamientoSaltoY,
                camaraOffsetX,
                ancho,
                alto,
                indexFila
            );

            if (spriteEmbestida == nullptr) return;

            int colEmbestida = indexColumnaEmbestida;
            if (colEmbestida >= COLS_EMBESTIDA) {
                colEmbestida = COLS_EMBESTIDA - 1;
            }

            int sourceXEmbestida = colEmbestida * ancho;
            int sourceYEmbestida = indexFila * alto;

            Rectangle corteEmbestida(
                sourceXEmbestida,
                sourceYEmbestida,
                ancho,
                alto
            );

            Rectangle destinoEmbestida(
                pantallaXEmbestida,
                pantallaYEmbestida,
                ancho * 2,
                alto * 2
            );

            g->InterpolationMode =
                System::Drawing::Drawing2D::InterpolationMode::NearestNeighbor;

            g->DrawImage(
                spriteEmbestida,
                destinoEmbestida,
                corteEmbestida,
                GraphicsUnit::Pixel
            );
            return;
        }
        // --- Animacion de disparo (shoot.png) ---
        // Usa su PROPIO indice de columna (indexColumnaDisparo), separado
        // del indexColumna normal de caminar/correr/saltar, para no
        // pisarse entre animaciones.
        if (estaDisparando) {
            if (spriteDisparar == nullptr) return;

            int colDisparo = indexColumnaDisparo;
            if (colDisparo >= COLS_DISPARAR) colDisparo = 0;

            int sourceXDisparo = colDisparo * ancho;
            int sourceYDisparo = indexFila * alto;
            Rectangle corteDisparo = Rectangle(sourceXDisparo, sourceYDisparo, ancho, alto);

            int pantallaXDisparo = mundoX - camaraOffsetX;
            int pantallaYDisparo = mundoY + desplazamientoSaltoY;
            Rectangle destinoDisparo = Rectangle(pantallaXDisparo, pantallaYDisparo, ancho * 2, alto * 2);

            g->DrawImage(spriteDisparar, destinoDisparo, corteDisparo, GraphicsUnit::Pixel);
            return;
        }

        // --- Animacion de golpe (golpe_kusi.png) ---
        // Mismo patron que el disparo: usa su propio indice de columna
        // (indexColumnaGolpe), separado del resto de animaciones.
        if (estaGolpeando) {
            if (spriteGolpe == nullptr) return;

            int colGolpe = indexColumnaGolpe;
            if (colGolpe >= COLS_GOLPE) colGolpe = 0;

            int sourceXGolpe = colGolpe * ancho;
            int sourceYGolpe = indexFila * alto;
            Rectangle corteGolpe = Rectangle(sourceXGolpe, sourceYGolpe, ancho, alto);

            int pantallaXGolpe = mundoX - camaraOffsetX;
            int pantallaYGolpe = mundoY + desplazamientoSaltoY;
            Rectangle destinoGolpe = Rectangle(pantallaXGolpe, pantallaYGolpe, ancho * 2, alto * 2);

            g->DrawImage(spriteGolpe, destinoGolpe, corteGolpe, GraphicsUnit::Pixel);
            return;
        }

        Image^ spriteActivo;
        int columnasSprite;

        if (estaSaltando) {
            spriteActivo = spriteSaltar;
            columnasSprite = COLS_SALTAR;
        }
        else if (corriendo) {
            spriteActivo = spriteCorrer;
            columnasSprite = COLS_CORRER;
        }
        else {
            spriteActivo = spriteCaminar;
            columnasSprite = COLS_CAMINAR;
        }

        if (spriteActivo == nullptr) return;

        if (indexColumna >= columnasSprite) indexColumna = 0;

        // Parpadeo durante inmunidad (se oculta cada par de frames)
        if (esInmune && (timerInmunidad % 4 < 2)) return;

        int sourceX = indexColumna * ancho;
        int sourceY = indexFila * alto;
        Rectangle corteSource = Rectangle(sourceX, sourceY, ancho, alto);

        g->InterpolationMode = System::Drawing::Drawing2D::InterpolationMode::NearestNeighbor;

        int pantallaX = mundoX - camaraOffsetX;
        int pantallaY = mundoY + desplazamientoSaltoY;

        Rectangle destinoPantalla = Rectangle(pantallaX, pantallaY, ancho * 2, alto * 2);

        g->DrawImage(spriteActivo, destinoPantalla, corteSource, GraphicsUnit::Pixel);
    }

    // Setters para que el GameManager inyecte las imagenes desde disco
    property Image^ SpriteCaminar { void set(Image^ value) { spriteCaminar = value; } }
    property Image^ SpriteCorrer { void set(Image^ value) { spriteCorrer = value; } }
    property Image^ SpriteSaltar { void set(Image^ value) { spriteSaltar = value; } }
    property Image^ SpriteDisparar { void set(Image^ value) { spriteDisparar = value; } }
    property Image^ SpriteGolpe { void set(Image^ value) { spriteGolpe = value; } }
    property Image^ SpriteEmbestida { void set(Image^ value) { spriteEmbestida = value; } }
    property Image^ SpriteEfectoEmbestida {
        void set(Image^ value) {
            efectoEmbestida->ConfigurarSprite(value);
        }
    }

    property bool EstaEmbistiendo {
        bool get() { return estaEmbistiendo; }
    }

    // Cuantos frames faltan para poder volver a embestir (0 = ya se puede).
    property int CooldownEmbestida {
        int get() { return cooldownEmbestida; }
    }

    // --- Propiedades publicas para que CHermana sincronice su propio salto ---
    property bool EstaSaltando { bool get() { return estaSaltando; } }
    property bool TieneHuaraca {
        bool get() { return tieneHuaraca; }
        void set(bool value) { tieneHuaraca = value; }
    }
    property bool TieneGolpe {
        bool get() { return tieneGolpe; }
        void set(bool value) { tieneGolpe = value; }
    }
    property int  DesplazamientoSaltoY { int get() { return desplazamientoSaltoY; } }
    property bool Corriendo { bool get() { return corriendo; } }
    property int  IndexFila { int get() { return indexFila; } }
};