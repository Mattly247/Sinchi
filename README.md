# Sinchi

Videojuego 2D en C++/CLI (Windows Forms) desarrollado como Trabajo Final del curso **Algoritmos (UPC, 2026)** por el equipo **The C++nquerors**.

Ambientado en el Tawantinsuyu, sigue a **Kusi**, que deserta del sistema imperial para salvar a su hermana **Cusi Coyllur** de ser sacrificada. El juego plantea el conflicto entre obedecer al sistema o proteger a un ser querido, a partir de una investigación sobre la deshumanización en el Imperio Incaico (capacocha, acllas, yanaconas).

## Qué incluye
- **3 niveles** con objetivos distintos: un largo recorrido escapando de los chasquis junto a la hermana, oleadas de arariwas (cuerpo a cuerpo y arqueros) y el jefe final, el Sacerdote (Willaq Umu).
- Historia narrada con 37 ilustraciones y capítulos entre niveles.
- Tienda con el camayoc, monedas, hojas de coca, infusión de muña y mejoras de la huaraca.
- HUD, pausa, menú, configuración y créditos.
- Sprites animados en las 4 direcciones, hechos a mano por el equipo.

## Controles
| Tecla | Acción |
|---|---|
| W A S D / flechas | Moverse |
| Shift | Correr |
| Espacio | Saltar |
| L | Disparar la huaraca |
| K | Golpe (embestida en el nivel 3) |
| C | Comer hoja de coca |
| V | Tomar infusión de muña (+30 de vida) |
| E | Hablar con el camayoc (tienda) |
| Esc | Pausa |
| X / O | Avanzar / omitir la historia |

## Configuración (`FILES/PARAMETERS.txt`)
Archivo de texto con 6 parámetros del juego (`CLAVE=valor`): vida máxima de Kusi, daño de los chasquis, vida de los arariwas, rondas del nivel 2, arqueros por ronda y vida del Sacerdote. Se lee al iniciar y se vuelve a escribir; si falta, tiene una línea mal escrita o un valor fuera de rango, el juego muestra un aviso y usa el valor por defecto.

## Puntajes (`FILES/SCORES.bin`)
Archivo binario con el ranking (nombre, puntaje, fecha, resultado y nivel alcanzado). Al terminar cada partida, con **YOU WIN** o **YOU LOST**, el juego pide el nombre, guarda el registro y muestra una ventana con el top 10. Puntaje: 300 por cada nivel completado, más las monedas, más la vida restante si se gana. Si el archivo está dañado, se avisa, se guarda una copia y se empieza un ranking nuevo.

## Diseño
Programación orientada a objetos con herencia y polimorfismo:
- `CEntidad` (abstracta) → `CPersonaje` → `CJugador`, `CHermana`; `CEnemigo` → `CChasqui`, `CArariwa`, `CArariwaArquero`, `CSacerdote`; `CMapa` → `MapaNivel1`, `MapaNivel2`, `MapaNivel3`.
- `CNivelBase` (abstracta) → `CGameManager`, `CGameManager2`, `CGameManager3`. La clase base reúne el estado de Kusi, el teclado, la pausa, la derrota y la huaraca; cada nivel implementa `actualizarCiclo`, `renderizarEscena` y `registrarTeclaAbajo`. `MyForm` maneja el nivel activo como `CNivelBase^` sin preguntar cuál es.
- `CConfiguracion` (`PARAMETERS.txt`), `CPuntajes` (`SCORES.bin`) y `CRecursos` (caché de imágenes, pinceles y fuentes).

## Cómo ejecutarlo
1. Visual Studio 2022 con la carga «Desarrollo para el escritorio con C++» y el componente C++/CLI.
2. Abrir `Sinchi.sln`, configuración `Debug | x64`, y ejecutar (F5).

Requiere Windows y .NET Framework 4.7.2. Los recursos (`Imagenes`, `Musica`, `historia`) se cargan desde la carpeta del proyecto, por eso hay que ejecutarlo desde Visual Studio.

## Recursos y uso de IA
- **Sprites:** dibujados a mano por el equipo.
- **Ilustraciones y fondos:** generados con ChatGPT y Gemini.
- **Música:** generada con Gemini.

El curso permitía IA con bitácora obligatoria; todo fue revisado y adaptado por el equipo. Las ilustraciones de la historia están comprimidas a JPG (1920 px) para que el repositorio sea liviano.

## Equipo
Trabajo grupal del curso Algoritmos (UPC):
- [Jheyson Salcedo](https://github.com/jheysonsalcedo21-dot) (u20251o850)
- [Mathias Lazo](https://github.com/Mattly247) (u20251k078)
- [Maricel Modesto](https://github.com/wonhiix) (u20251j569)

Antes de esta versión en Windows Forms, el juego tuvo una primera versión en consola durante el ciclo.

## Mejoras posteriores a la entrega
Después de la entrega se mejoró el código sin cambiar el juego (una mejora por commit):
- Proyecto renombrado de `TF` a `Sinchi` e ilustraciones de la historia comprimidas (de 305 MB a 20 MB).
- Corrección del ícono de la moneda en la tienda.
- `FILES/PARAMETERS.txt` y `FILES/SCORES.bin` con validación y mensajes de error, como pedía el enunciado.
- Cada imagen se carga una sola vez y se comparte entre niveles.
- Pinceles, lápices y fuentes del HUD, el menú y la tienda se reutilizan en lugar de crearse en cada fotograma.
- Clase base `CNivelBase` para los 3 niveles y `MyForm` con polimorfismo, eliminando código repetido.

La versión de la entrega original está en la etiqueta `v1.0-tb2`.
