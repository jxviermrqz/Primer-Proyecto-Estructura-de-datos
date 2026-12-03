/*
 * Fecha: 03/12/2026
 * Autores: Marquez Carrillo Javier Alejandro C.I. 33.410.609
 *          Moreno Sanchez Luzclaire C.I. 32.408.642
 * Asunto: Proyecto de Archivos Binarios y Texto -  FlashEnvios
 */

#pragma once
#include <cctype>
#include <cmath>
#include <cstring>
#include <fstream>

// ============================================================================
// PARTE 1: FUNCIONES DE VALIDACION Y MANEJO SEGURO DE CADENAS
// ============================================================================
namespace Validaciones {

    // Copia cadenas de forma segura en arreglos char[] para evitar desbordamientos en binario
    inline void copiarTexto(char* destino, const char* origen, size_t tam) {
        if (destino == nullptr || tam == 0) return;
        if (origen == nullptr) {
            destino[0] = '\0';
            return;
        }
        std::strncpy(destino, origen, tam - 1);
        destino[tam - 1] = '\0';
    }

    inline bool esVacioOSoloEspacios(const char* texto) {
        if (texto == nullptr || texto[0] == '\0') return true;
        for (size_t i = 0; texto[i] != '\0'; ++i) {
            if (!std::isspace(static_cast<unsigned char>(texto[i]))) {
                return false;
            }
        }
        return true;
    }

    inline bool tieneDigitos(const char* texto) {
        if (texto == nullptr) return false;
        for (size_t i = 0; texto[i] != '\0'; ++i) {
            if (std::isdigit(static_cast<unsigned char>(texto[i]))) {
                return true;
            }
        }
        return false;
    }

    inline bool soloDigitos(const char* texto) {
        if (esVacioOSoloEspacios(texto)) return false;
        for (size_t i = 0; texto[i] != '\0'; ++i) {
            if (!std::isdigit(static_cast<unsigned char>(texto[i]))) {
                return false;
            }
        }
        return true;
    }

    // Valida formato de cedula (ej. V-12345678, E-87654321 o 12345678; minimo 6 digitos)
    inline bool cedulaValida(const char* texto) {
        if (esVacioOSoloEspacios(texto)) return false;
        size_t i = 0;
        size_t len = std::strlen(texto);

        if (len >= 3 && (texto[1] == '-' || texto[1] == ' ')) {
            char pref = static_cast<char>(std::toupper(static_cast<unsigned char>(texto[0])));
            if (pref != 'V' && pref != 'E' && pref != 'J' && pref != 'P') return false;
            i = 2;
        }

        if (i >= len) return false;
        int digitos = 0;
        for (; i < len; ++i) {
            unsigned char ch = static_cast<unsigned char>(texto[i]);
            if (std::isspace(ch)) continue;
            if (!std::isdigit(ch)) return false;
            ++digitos;
        }
        return digitos >= 6 && digitos <= 10;
    }

    // Acepta importes finitos y no negativos; evita NaN e infinito en los .dat.
    inline bool montoValido(double monto) {
        return std::isfinite(monto) && monto >= 0.0;
    }

    inline bool idValido(int id) {
        return id > 0;
    }
}

// ============================================================================
// PARTE 2: CLASES DE ENTIDADES (SIN std::string PARA PERSISTENCIA BINARIA)
// ============================================================================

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

    bool setId(int valor) {
        if (!Validaciones::idValido(valor)) return false;
        id = valor;
        return true;
    }

    bool setCedula(const char* valor) {
        if (!Validaciones::cedulaValida(valor)) return false;
        Validaciones::copiarTexto(cedula, valor, sizeof(cedula));
        return true;
    }

    bool setNombre(const char* valor) {
        if (Validaciones::esVacioOSoloEspacios(valor) || Validaciones::tieneDigitos(valor)) return false;
        Validaciones::copiarTexto(nombre, valor, sizeof(nombre));
        return true;
    }

    bool setTelefono(const char* valor) {
        if (!Validaciones::soloDigitos(valor)) return false;
        Validaciones::copiarTexto(telefono, valor, sizeof(telefono));
        return true;
    }

    bool setDireccion(const char* valor) {
        if (Validaciones::esVacioOSoloEspacios(valor)) return false;
        Validaciones::copiarTexto(direccion, valor, sizeof(direccion));
        return true;
    }

    void setActivo(bool estado) { activo = estado; }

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
    bool disponible;
    int sucursalActualId;
    int entregasCompletadas;
    int entregasDia;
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
        sucursalActualId = -1;
        entregasCompletadas = 0;
        entregasDia = 0;
        sumaCalificaciones = 0.0;
        totalCalificaciones = 0;
        activo = true;
    }

    bool setId(int valor) {
        if (!Validaciones::idValido(valor)) return false;
        id = valor;
        return true;
    }

    bool setCedula(const char* valor) {
        if (!Validaciones::cedulaValida(valor)) return false;
        Validaciones::copiarTexto(cedula, valor, sizeof(cedula));
        return true;
    }

    bool setNombre(const char* valor) {
        if (Validaciones::esVacioOSoloEspacios(valor) || Validaciones::tieneDigitos(valor)) return false;
        Validaciones::copiarTexto(nombre, valor, sizeof(nombre));
        return true;
    }

    bool setPlaca(const char* valor) {
        if (Validaciones::esVacioOSoloEspacios(valor)) return false;
        size_t len = std::strlen(valor);
        if (len < 4 || len >= sizeof(placa)) return false;

        for (size_t i = 0; i < len; ++i) {
            unsigned char ch = static_cast<unsigned char>(valor[i]);
            if (!std::isalnum(ch)) return false;
            placa[i] = static_cast<char>(std::toupper(ch));
        }
        placa[len] = '\0';
        return true;
    }

    bool agregarCalificacion(double puntos) {
        if (!std::isfinite(puntos) || puntos < 1.0 || puntos > 5.0) return false;
        sumaCalificaciones += puntos;
        totalCalificaciones++;
        return true;
    }

    // Sin calificaciones previas inicia con promedio base de 5.0
    double getCalificacionPromedio() const {
        if (totalCalificaciones == 0) return 5.0;
        return sumaCalificaciones / totalCalificaciones;
    }

    void setDisponible(bool estado) { disponible = estado; }
    void setSucursalActualId(int idSucursal) { sucursalActualId = idSucursal; }
    void sumarEntrega() {
        entregasCompletadas++;
        entregasDia++;
    }
    void reiniciarContadorDia() { entregasDia = 0; }
    void setActivo(bool estado) { activo = estado; }

    int getId() const { return id; }
    const char* getCedula() const { return cedula; }
    const char* getNombre() const { return nombre; }
    const char* getPlaca() const { return placa; }
    bool estaDisponible() const { return disponible; }
    int getSucursalActualId() const { return sucursalActualId; }
    int getEntregasCompletadas() const { return entregasCompletadas; }
    int getEntregasDia() const { return entregasDia; }
    bool estaActivo() const { return activo; }
};

class Sucursal {
private:
    int id;
    char nombre[60];
    double tarifaBase;
    int paquetesRecibidos;
    int recibidosDia;
    bool activo;

public:
    Sucursal() {
        id = 0;
        nombre[0] = '\0';
        tarifaBase = 0.0;
        paquetesRecibidos = 0;
        recibidosDia = 0;
        activo = true;
    }

    bool setId(int valor) {
        if (!Validaciones::idValido(valor)) return false;
        id = valor;
        return true;
    }

    bool setNombre(const char* valor) {
        if (Validaciones::esVacioOSoloEspacios(valor) || Validaciones::tieneDigitos(valor)) return false;
        Validaciones::copiarTexto(nombre, valor, sizeof(nombre));
        return true;
    }

    bool setTarifaBase(double monto) {
        if (!Validaciones::montoValido(monto)) return false;
        tarifaBase = monto;
        return true;
    }

    void sumarRecepcion() {
        paquetesRecibidos++;
        recibidosDia++;
    }
    void reiniciarContadorDia() { recibidosDia = 0; }
    void setActivo(bool estado) { activo = estado; }

    int getId() const { return id; }
    const char* getNombre() const { return nombre; }
    double getTarifaBase() const { return tarifaBase; }
    int getPaquetesRecibidos() const { return paquetesRecibidos; }
    int getRecibidosDia() const { return recibidosDia; }
    bool estaActivo() const { return activo; }
};

class TarifaPaquete {
private:
    int id;
    char descripcion[60];
    double recargoAdicional;
    bool activo;

public:
    TarifaPaquete() {
        id = 0;
        descripcion[0] = '\0';
        recargoAdicional = 0.0;
        activo = true;
    }

    bool setId(int valor) {
        if (!Validaciones::idValido(valor)) return false;
        id = valor;
        return true;
    }

    bool setDescripcion(const char* valor) {
        if (Validaciones::esVacioOSoloEspacios(valor)) return false;
        Validaciones::copiarTexto(descripcion, valor, sizeof(descripcion));
        return true;
    }

    bool setRecargoAdicional(double monto) {
        if (!Validaciones::montoValido(monto)) return false;
        recargoAdicional = monto;
        return true;
    }

    void setActivo(bool estado) { activo = estado; }

    int getId() const { return id; }
    const char* getDescripcion() const { return descripcion; }
    double getRecargoAdicional() const { return recargoAdicional; }
    bool estaActivo() const { return activo; }
};

class Encomienda {
private:
    int id;
    char codigoRastreo[24];
    char cedulaCliente[24];
    char destinatario[80];
    int sucursalOrigenId;
    int sucursalDestinoId;
    int tarifaId;
    int repartidorId;
    double costoTotal;
    char estado[20];
    char fechaRegistro[12]; // Formato YYYY-MM-DD para identificar la jornada
    bool activo;

public:
    Encomienda() {
        id = 0;
        codigoRastreo[0] = '\0';
        cedulaCliente[0] = '\0';
        destinatario[0] = '\0';
        sucursalOrigenId = -1;
        sucursalDestinoId = -1;
        tarifaId = -1;
        repartidorId = -1;
        costoTotal = 0.0;
        Validaciones::copiarTexto(estado, "En espera", sizeof(estado));
        fechaRegistro[0] = '\0';
        activo = true;
    }

    bool setId(int valor) {
        if (!Validaciones::idValido(valor)) return false;
        id = valor;
        return true;
    }

    bool setCodigoRastreo(const char* codigo) {
        if (Validaciones::esVacioOSoloEspacios(codigo)) return false;
        Validaciones::copiarTexto(codigoRastreo, codigo, sizeof(codigoRastreo));
        return true;
    }

    bool setCedulaCliente(const char* cedula) {
        if (!Validaciones::cedulaValida(cedula)) return false;
        Validaciones::copiarTexto(cedulaCliente, cedula, sizeof(cedulaCliente));
        return true;
    }

    bool setDestinatario(const char* nombre) {
        if (Validaciones::esVacioOSoloEspacios(nombre) || Validaciones::tieneDigitos(nombre)) return false;
        Validaciones::copiarTexto(destinatario, nombre, sizeof(destinatario));
        return true;
    }

    bool setSucursalOrigenId(int idOrigen) {
        if (!Validaciones::idValido(idOrigen)) return false;
        sucursalOrigenId = idOrigen;
        return true;
    }

    bool setSucursalDestinoId(int idDestino) {
        if (!Validaciones::idValido(idDestino)) return false;
        sucursalDestinoId = idDestino;
        return true;
    }

    bool setTarifaId(int idTarifa) {
        if (!Validaciones::idValido(idTarifa)) return false;
        tarifaId = idTarifa;
        return true;
    }

    void setRepartidorId(int idRep) { repartidorId = idRep; }

    bool setCostoTotal(double monto) {
        if (!Validaciones::montoValido(monto)) return false;
        costoTotal = monto;
        return true;
    }

    bool setEstado(const char* nuevoEstado) {
        if (Validaciones::esVacioOSoloEspacios(nuevoEstado)) return false;
        Validaciones::copiarTexto(estado, nuevoEstado, sizeof(estado));
        return true;
    }

    bool setFechaRegistro(const char* fecha) {
        if (Validaciones::esVacioOSoloEspacios(fecha)) return false;
        Validaciones::copiarTexto(fechaRegistro, fecha, sizeof(fechaRegistro));
        return true;
    }

    void setActivo(bool estadoActivo) { activo = estadoActivo; }

    int getId() const { return id; }
    const char* getCodigoRastreo() const { return codigoRastreo; }
    const char* getCedulaCliente() const { return cedulaCliente; }
    const char* getDestinatario() const { return destinatario; }
    int getSucursalOrigenId() const { return sucursalOrigenId; }
    int getSucursalDestinoId() const { return sucursalDestinoId; }
    int getTarifaId() const { return tarifaId; }
    int getRepartidorId() const { return repartidorId; }
    double getCostoTotal() const { return costoTotal; }
    const char* getEstado() const { return estado; }
    const char* getFechaRegistro() const { return fechaRegistro; }
    bool estaActivo() const { return activo; }
};

// ============================================================================
// PARTE 3: PLANTILLAS GENERICAS DE ACCESO DIRECTO A ARCHIVOS BINARIOS (.dat)
// ============================================================================

template <typename T>
bool guardarRegistro(const char* ruta, const T& registro) {
    std::ofstream archivo(ruta, std::ios::binary | std::ios::app);
    if (!archivo.is_open()) return false;
    archivo.write(reinterpret_cast<const char*>(&registro), sizeof(T));
    return archivo.good();
}

template <typename T>
int buscarIndicePorId(const char* ruta, int idBuscado) {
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
bool leerEnIndice(const char* ruta, int indice, T& destino) {
    if (indice < 0) return false;
    std::ifstream archivo(ruta, std::ios::binary);
    if (!archivo.is_open()) return false;

    archivo.seekg(static_cast<std::streamoff>(indice) * sizeof(T), std::ios::beg);
    return static_cast<bool>(archivo.read(reinterpret_cast<char*>(&destino), sizeof(T)));
}

template <typename T>
bool escribirEnIndice(const char* ruta, int indice, const T& registro) {
    if (indice < 0) return false;
    std::fstream archivo(ruta, std::ios::binary | std::ios::in | std::ios::out);
    if (!archivo.is_open()) return false;

    archivo.seekp(static_cast<std::streamoff>(indice) * sizeof(T), std::ios::beg);
    archivo.write(reinterpret_cast<const char*>(&registro), sizeof(T));
    return archivo.good();
}

// Eliminacion logica: marca activo = false conservando la posicion fisica del registro
template <typename T>
bool eliminarPorId(const char* ruta, int idBuscado) {
    int indice = buscarIndicePorId<T>(ruta, idBuscado);
    if (indice < 0) return false;

    T registro;
    if (!leerEnIndice(ruta, indice, registro)) return false;
    if (registro.getId() != idBuscado || !registro.estaActivo()) return false;

    registro.setActivo(false);
    return escribirEnIndice(ruta, indice, registro);
}

template <typename T>
int contarActivos(const char* ruta) {
    std::ifstream archivo(ruta, std::ios::binary);
    if (!archivo.is_open()) return 0;

    T registro;
    int total = 0;
    while (archivo.read(reinterpret_cast<char*>(&registro), sizeof(T))) {
        if (registro.estaActivo()) ++total;
    }
    return total;
}

template <typename T>
bool existeId(const char* ruta, int idBuscado, int idExcluir = -1) {
    std::ifstream archivo(ruta, std::ios::binary);
    if (!archivo.is_open()) return false;

    T registro;
    while (archivo.read(reinterpret_cast<char*>(&registro), sizeof(T))) {
        if (registro.estaActivo() && registro.getId() != idExcluir && registro.getId() == idBuscado) {
            return true;
        }
    }
    return false;
}

template <typename T>
bool existeCedula(const char* ruta, const char* cedulaBuscada, int idExcluir = -1) {
    if (cedulaBuscada == nullptr) return false;
    std::ifstream archivo(ruta, std::ios::binary);
    if (!archivo.is_open()) return false;

    T registro;
    while (archivo.read(reinterpret_cast<char*>(&registro), sizeof(T))) {
        if (registro.estaActivo() && registro.getId() != idExcluir) {
            if (std::strcmp(registro.getCedula(), cedulaBuscada) == 0) {
                return true;
            }
        }
    }
    return false;
}

// Regla obligatoria del proyecto: mas clientes que repartidores, y mas repartidores que sucursales
inline bool validarProporcion(const char* rutaClientes,
                             const char* rutaRepartidores,
                             const char* rutaSucursales,
                             int& cantClientes,
                             int& cantRepartidores,
                             int& cantSucursales) {
    cantClientes = contarActivos<Cliente>(rutaClientes);
    cantRepartidores = contarActivos<Repartidor>(rutaRepartidores);
    cantSucursales = contarActivos<Sucursal>(rutaSucursales);

    return (cantClientes > cantRepartidores) && (cantRepartidores > cantSucursales);
}