#pragma once
#include <cctype>
#include <cstring>

class Cliente {
private:
    int id;
    char cedula[24];
    char nombre[80];
    char telefono[25];
    char direccion[120];
    bool activo;

    void copiar(char* dest, const char* src, size_t tam) {
        if (tam == 0) return;
        std::strncpy(dest, src, tam - 1);
        dest[tam - 1] = '\0';
    }

    bool estaVacioOSoloEspacios(const char* texto) const {
        if (texto == nullptr || texto[0] == '\0') return true;
        for (size_t i = 0; texto[i] != '\0'; ++i) {
            if (!std::isspace(static_cast<unsigned char>(texto[i]))) {
                return false;
            }
        }
        return true;
    }

public:
    Cliente() {
        id = 0;
        cedula[0] = '\0';
        nombre[0] = '\0';
        telefono[0] = '\0';
        direccion[0] = '\0';
        activo = true;
    }

    bool setCedula(const char* c) {
        if (estaVacioOSoloEspacios(c)) return false;
        copiar(cedula, c, sizeof(cedula));
        return true;
    }

    bool setNombre(const char* n) {
        if (estaVacioOSoloEspacios(n)) return false;
        for (size_t i = 0; n[i] != '\0'; ++i) {
            unsigned char ch = static_cast<unsigned char>(n[i]);
            if (std::isdigit(ch)) return false; // No permite números en el nombre
        }
        copiar(nombre, n, sizeof(nombre));
        return true;
    }

    bool setTelefono(const char* t) {
        if (estaVacioOSoloEspacios(t)) return false;
        for (size_t i = 0; t[i] != '\0'; ++i) {
            unsigned char ch = static_cast<unsigned char>(t[i]);
            if (!std::isdigit(ch)) return false; // Solo dígitos
        }
        copiar(telefono, t, sizeof(telefono));
        return true;
    }

    bool setDireccion(const char* d) {
        if (estaVacioOSoloEspacios(d)) return false;
        copiar(direccion, d, sizeof(direccion));
        return true;
    }

    void setId(int _id) { id = _id; }
    void setActivo(bool _activo) { activo = _activo; }

    int getId() const { return id; }
    const char* getCedula() const { return cedula; }
    const char* getNombre() const { return nombre; }
    const char* getTelefono() const { return telefono; }
    const char* getDireccion() const { return direccion; }
    bool estaActivo() const { return activo; }
};

int main (){
	return 0;
}