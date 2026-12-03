#pragma once
#include <cctype>
#include <cstring>
#include <fstream>

namespace Validaciones {

    inline void copiarTexto(char* destino, const char* origen, size_t tam) {
        if (destino == nullptr || tam == 0) return;
        if (origen == nullptr) {
            destino[0] = '\0';
            return;
        }
        std::strncpy(destino, origen, tam - 1);
        destino[tam - 1] = '\0';
    }

    inline bool esTextoVacioOSoloEspacios(const char* texto) {
        if (texto == nullptr || texto[0] == '\0') return true;
        for (size_t i = 0; texto[i] != '\0'; ++i) {
            if (!std::isspace(static_cast<unsigned char>(texto[i]))) {
                return false;
            }
        }
        return true;
    }

    inline bool contieneDigitos(const char* texto) {
        if (texto == nullptr) return false;
        for (size_t i = 0; texto[i] != '\0'; ++i) {
            if (std::isdigit(static_cast<unsigned char>(texto[i]))) {
                return true;
            }
        }
        return false;
    }

    inline bool soloDigitos(const char* texto) {
        if (esTextoVacioOSoloEspacios(texto)) return false;
        for (size_t i = 0; texto[i] != '\0'; ++i) {
            if (!std::isdigit(static_cast<unsigned char>(texto[i]))) {
                return false;
            }
        }
        return true;
    }

    inline bool esMontoValido(double monto) {
        return monto >= 0.0;
    }

    inline bool esIdValido(int id) {
        return id > 0;
    }
}

class Cliente {
private:
    int id;
    char cedula[24];
    char nombre[80];
    char telefono[25];
    char direccion[120];
    bool activo;

public:
    Cliente() {
        id = 0;
        cedula[0] = '\0';
        nombre[0] = '\0';
        telefono[0] = '\0';
        direccion[0] = '\0';
        activo = true;
    }

    bool setId(int _id) {
        if (!Validaciones::esIdValido(_id)) return false;
        id = _id;
        return true;
    }

    bool setCedula(const char* c) {
        if (Validaciones::esTextoVacioOSoloEspacios(c)) return false;
        Validaciones::copiarTexto(cedula, c, sizeof(cedula));
        return true;
    }

    bool setNombre(const char* n) {
        if (Validaciones::esTextoVacioOSoloEspacios(n)) return false;
        if (Validaciones::contieneDigitos(n)) return false;
        Validaciones::copiarTexto(nombre, n, sizeof(nombre));
        return true;
    }

    bool setTelefono(const char* t) {
        if (!Validaciones::soloDigitos(t)) return false;
        Validaciones::copiarTexto(telefono, t, sizeof(telefono));
        return true;
    }

    bool setDireccion(const char* d) {
        if (Validaciones::esTextoVacioOSoloEspacios(d)) return false;
        Validaciones::copiarTexto(direccion, d, sizeof(direccion));
        return true;
    }

    void setActivo(bool _activo) { activo = _activo; }

    int getId() const { return id; }
    const char* getCedula() const { return cedula; }
    const char* getNombre() const { return nombre; }
    const char* getTelefono() const { return telefono; }
    const char* getDireccion() const { return direccion; }
    bool estaActivo() const { return activo; }
};

class Repartidor {
private:
    int id;
    char cedula[24];
    char nombre[80];
    char placa[16];
    bool disponible;          // true = Disponible, false = Ocupado
    int zonaActualId;
    int entregasCompletadas;
    double sumaCalificaciones;
    int totalCalificaciones;
    bool activo;

public:
    Repartidor() {
        id = 0;
        cedula[0] = '\0';
        nombre[0] = '\0';
        placa[0] = '\0';
        disponible = true;
        zonaActualId = -1;
        entregasCompletadas = 0;
        sumaCalificaciones = 0.0;
        totalCalificaciones = 0;
        activo = true;
    }

    bool setId(int _id) {
        if (!Validaciones::esIdValido(_id)) return false;
        id = _id;
        return true;
    }

    bool setCedula(const char* c) {
        if (Validaciones::esTextoVacioOSoloEspacios(c)) return false;
        Validaciones::copiarTexto(cedula, c, sizeof(cedula));
        return true;
    }

    bool setNombre(const char* n) {
        if (Validaciones::esTextoVacioOSoloEspacios(n)) return false;
        if (Validaciones::contieneDigitos(n)) return false;
        Validaciones::copiarTexto(nombre, n, sizeof(nombre));
        return true;
    }

    bool setPlaca(const char* p) {
        if (Validaciones::esTextoVacioOSoloEspacios(p)) return false;
        size_t len = std::strlen(p);
        if (len < 4 || len >= sizeof(placa)) return false;

        for (size_t i = 0; i < len; ++i) {
            unsigned char ch = static_cast<unsigned char>(p[i]);
            if (!std::isalnum(ch)) return false;
        }

        for (size_t i = 0; i < len; ++i) {
            unsigned char ch = static_cast<unsigned char>(p[i]);
            placa[i] = static_cast<char>(std::toupper(ch));
        }
        placa[len] = '\0';
        return true;
    }

    bool agregarCalificacion(double puntos) {
        if (puntos <= 0.0 || puntos > 5.0) return false;
        sumaCalificaciones += puntos;
        totalCalificaciones++;
        return true;
    }

    double getCalificacionPromedio() const {
        if (totalCalificaciones == 0) return 5.0;
        return sumaCalificaciones / totalCalificaciones;
    }

    void setDisponible(bool _disp) { disponible = _disp; }
    void setZonaActualId(int _zonaId) { zonaActualId = _zonaId; }
    void registrarEntregaExitosa() { entregasCompletadas++; }
    void setActivo(bool _act) { activo = _act; }

    int getId() const { return id; }
    const char* getCedula() const { return cedula; }
    const char* getNombre() const { return nombre; }
    const char* getPlaca() const { return placa; }
    bool estaDisponible() const { return disponible; }
    int getZonaActualId() const { return zonaActualId; }
    int getEntregasCompletadas() const { return entregasCompletadas; }
    bool estaActivo() const { return activo; }
};

class Zona {
private:
    int id;
    char nombre[60];
    double tarifaBase;
    int paquetesRecibidos;
    bool activo;

public:
    Zona() {
        id = 0;
        nombre[0] = '\0';
        tarifaBase = 0.0;
        paquetesRecibidos = 0;
        activo = true;
    }

    bool setId(int _id) {
        if (!Validaciones::esIdValido(_id)) return false;
        id = _id;
        return true;
    }

    bool setNombre(const char* _nombre) {
        if (Validaciones::esTextoVacioOSoloEspacios(_nombre)) return false;
        Validaciones::copiarTexto(nombre, _nombre, sizeof(nombre));
        return true;
    }

    bool setTarifaBase(double _tarifa) {
        if (!Validaciones::esMontoValido(_tarifa)) return false;
        tarifaBase = _tarifa;
        return true;
    }

    void setActivo(bool _activo) { activo = _activo; }
    void registrarRecepcion() { paquetesRecibidos++; }

    int getId() const { return id; }
    const char* getNombre() const { return nombre; }
    double getTarifaBase() const { return tarifaBase; }
    int getPaquetesRecibidos() const { return paquetesRecibidos; }
    bool estaActivo() const { return activo; }
};

class CategoriaPaquete {
private:
    int id;
    char descripcion[60];
    double recargoAdicional;
    bool activo;

public:
    CategoriaPaquete() {
        id = 0;
        descripcion[0] = '\0';
        recargoAdicional = 0.0;
        activo = true;
    }

    bool setId(int _id) {
        if (!Validaciones::esIdValido(_id)) return false;
        id = _id;
        return true;
    }

    bool setDescripcion(const char* _desc) {
        if (Validaciones::esTextoVacioOSoloEspacios(_desc)) return false;
        Validaciones::copiarTexto(descripcion, _desc, sizeof(descripcion));
        return true;
    }

    bool setRecargoAdicional(double _recargo) {
        if (!Validaciones::esMontoValido(_recargo)) return false;
        recargoAdicional = _recargo;
        return true;
    }

    void setActivo(bool _activo) { activo = _activo; }

    int getId() const { return id; }
    const char* getDescripcion() const { return descripcion; }
    double getRecargoAdicional() const { return recargoAdicional; }
    bool estaActivo() const { return activo; }
};

// --- Operaciones de acceso directo en archivos binarios (.dat) ---

template <typename T>
bool agregarRegistroBinario(const char* ruta, const T& registro) {
    std::ofstream archivo(ruta, std::ios::binary | std::ios::app);
    if (!archivo.is_open()) return false;

    archivo.write(reinterpret_cast<const char*>(&registro), sizeof(T));
    return archivo.good();
}

template <typename T>
int buscarIndiceActivoPorId(const char* ruta, int idBuscado) {
    std::ifstream archivo(ruta, std::ios::binary);
    if (!archivo.is_open()) return -1;

    T registro;
    int indice = 0;

    while (archivo.read(reinterpret_cast<char*>(&registro), sizeof(T))) {
        if (registro.estaActivo() && registro.getId() == idBuscado) {
            return indice;
        }
        ++indice;
    }
    return -1;
}

template <typename T>
bool leerRegistroEnIndice(const char* ruta, int indice, T& destino) {
    if (indice < 0) return false;

    std::ifstream archivo(ruta, std::ios::binary);
    if (!archivo.is_open()) return false;

    archivo.seekg(static_cast<std::streamoff>(indice) * sizeof(T), std::ios::beg);
    return static_cast<bool>(archivo.read(reinterpret_cast<char*>(&destino), sizeof(T)));
}

template <typename T>
bool sobrescribirEnIndice(const char* ruta, int indice, const T& registroActualizado) {
    if (indice < 0) return false;

    std::fstream archivo(ruta, std::ios::binary | std::ios::in | std::ios::out);
    if (!archivo.is_open()) return false;

    std::streamoff pos = static_cast<std::streamoff>(indice) * sizeof(T);
    archivo.seekp(pos, std::ios::beg);
    archivo.write(reinterpret_cast<const char*>(&registroActualizado), sizeof(T));
    return archivo.good();
}

template <typename T>
bool darBajaLogicaPorId(const char* ruta, int idBuscado) {
    int indice = buscarIndiceActivoPorId<T>(ruta, idBuscado);
    if (indice < 0) return false;

    T registro;
    if (!leerRegistroEnIndice(ruta, indice, registro)) return false;

    // Verificacion extra: confirmar que el ID leido coincide con el solicitado
    if (registro.getId() != idBuscado || !registro.estaActivo()) {
        return false;
    }

    registro.setActivo(false);
    return sobrescribirEnIndice(ruta, indice, registro);
}