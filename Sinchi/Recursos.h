#pragma once

using namespace System;
using namespace System::Drawing;
using namespace System::Collections::Generic;

// ============================================================
//  CRecursos
//  Cache de imagenes: cada archivo se carga desde disco una sola
//  vez y despues se reutiliza. Antes, cada nivel (y cada reinicio
//  de nivel) volvia a leer los mismos sprites de Kusi, los
//  arariwas, la moneda, etc.
//  Si el archivo no existe, lanza la misma excepcion que
//  Image::FromFile, asi que los try/catch existentes siguen igual.
//  Tambien guarda pinceles, lapices y fuentes: antes el HUD, el menu
//  y la tienda los creaban y destruian en cada fotograma.
//  Los objetos compartidos NO deben modificarse ni destruirse.
// ============================================================
public ref class CRecursos abstract sealed
{
private:
    static Dictionary<String^, Image^>^ imagenes;
    static Dictionary<int, SolidBrush^>^ pinceles;
    static Dictionary<String^, Pen^>^ lapices;
    static Dictionary<String^, Font^>^ fuentes;

    static CRecursos()
    {
        imagenes = gcnew Dictionary<String^, Image^>(StringComparer::OrdinalIgnoreCase);
        pinceles = gcnew Dictionary<int, SolidBrush^>();
        lapices = gcnew Dictionary<String^, Pen^>();
        fuentes = gcnew Dictionary<String^, Font^>();
    }

public:
    static Image^ Imagen(String^ ruta)
    {
        Image^ imagen = nullptr;
        if (imagenes->TryGetValue(ruta, imagen)) return imagen;
        imagen = Image::FromFile(ruta);
        imagenes->Add(ruta, imagen);
        return imagen;
    }

    static SolidBrush^ Pincel(Color color)
    {
        int clave = color.ToArgb();
        SolidBrush^ pincel = nullptr;
        if (!pinceles->TryGetValue(clave, pincel)) {
            pincel = gcnew SolidBrush(color);
            pinceles->Add(clave, pincel);
        }
        return pincel;
    }

    static Pen^ Lapiz(Color color, float grosor)
    {
        String^ clave = String::Format("{0}|{1}", color.ToArgb(), grosor);
        Pen^ lapiz = nullptr;
        if (!lapices->TryGetValue(clave, lapiz)) {
            lapiz = gcnew Pen(color, grosor);
            lapices->Add(clave, lapiz);
        }
        return lapiz;
    }

    static Pen^ Lapiz(Color color)
    {
        return Lapiz(color, 1.0f);
    }

    static Font^ Fuente(String^ familia, float tamano, FontStyle estilo)
    {
        String^ clave = String::Format("{0}|{1}|{2}", familia, tamano, (int)estilo);
        Font^ fuente = nullptr;
        if (!fuentes->TryGetValue(clave, fuente)) {
            fuente = gcnew Font(familia, tamano, estilo);
            fuentes->Add(clave, fuente);
        }
        return fuente;
    }
};
