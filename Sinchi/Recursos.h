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
//  Las imagenes compartidas NO deben modificarse ni destruirse.
// ============================================================
public ref class CRecursos abstract sealed
{
private:
    static Dictionary<String^, Image^>^ imagenes;

    static CRecursos()
    {
        imagenes = gcnew Dictionary<String^, Image^>(StringComparer::OrdinalIgnoreCase);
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
};
