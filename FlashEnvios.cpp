/*
 * Fecha: 03/12/2026
 * Autores: Marquez Carrillo Javier Alejandro C.I. 33.410.609
 *          Moreno Sanchez Luzclaire C.I. 32.408.642
 * Asunto: Proyecto de Archivos Binarios y Texto -  FlashEnvios
 */
 
#include <iostream>
#include <limits>
#include <fstream>
#include <cstdlib>
#include <ctime>
#include <cstring>
#include <cstdio>
#include <vector>
#include <string>
#include <algorithm>
#if defined(_WIN32)
#include <windows.h>
#endif
#include "clases_binario.h"

// ============================================================================
// PARTE 1: RUTAS DE ARCHIVOS BINARIOS (.dat) Y ARCHIVOS DE TEXTO (.csv / .txt)
// ============================================================================
const char* RUTA_CLIENTES     = "clientes.dat";
const char* RUTA_REPARTIDORES = "repartidores.dat";
const char* RUTA_SUCURSALES   = "sucursales.dat";
const char* RUTA_TARIFAS      = "tarifas_paquete.dat";
const char* RUTA_ENCOMIENDAS  = "encomiendas.dat";
const char* RUTA_LOG_CSV      = "operaciones_flash_envios.csv";
const char* RUTA_CIERRE_TXT   = "reporte_cierre_jornada.txt";

// ============================================================================
// PARTE 2: ENFOQUE HIBRIDO DE CONSOLA (gotoxy + limpiarPantalla)
// ============================================================================

// Posiciona el cursor en (x, y) en consola (Windows API con respaldo ANSI)
void gotoxy(int x, int y) {
    if (x < 0) x = 0;
    if (y < 0) y = 0;
#if defined(_WIN32)
    COORD coord;
    coord.X = static_cast<SHORT>(x);
    coord.Y = static_cast<SHORT>(y);
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), coord);
#else
    std::cout << "\033[" << (y + 1) << ";" << (x + 1) << "H";
#endif
}

// Limpia la pantalla para redibujar encima o iniciar flujos secuenciales sin cortes
void limpiarPantalla() {
#if defined(_WIN32)
    std::system("cls");
#else
    std::cout << "\033[2J\033[H";
#endif
}

// Imprime una linea centrada horizontalmente alrededor de una columna base
void imprimirCentrado(int y, const char* texto, int anchoConsola = 80) {
    int len = static_cast<int>(std::strlen(texto));
    int x = (anchoConsola - len) / 2;
    if (x < 2) x = 2;
    gotoxy(x, y);
    std::cout << texto;
}

// Dibuja un recuadro tipo "mini pantalla" para menus y avisos compactos
void dibujarRecuadro(int x, int y, int ancho, int alto) {
    if (ancho < 4 || alto < 3) return;
    gotoxy(x, y);
    std::cout << "+";
    for (int i = 1; i < ancho - 1; ++i) std::cout << "-";
    std::cout << "+";

    for (int fila = 1; fila < alto - 1; ++fila) {
        gotoxy(x, y + fila);
        std::cout << "|";
        gotoxy(x + ancho - 1, y + fila);
        std::cout << "|";
    }

    gotoxy(x, y + alto - 1);
    std::cout << "+";
    for (int i = 1; i < ancho - 1; ++i) std::cout << "-";
    std::cout << "+";
}

// ============================================================================
// PARTE 3: UTILIDADES DE ENTRADA, FECHA, LOG CSV Y CODIGO DE RASTREO
// ============================================================================

void limpiarEntrada() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

void pausarConsola() {
    std::cout << "\nPresione Enter para continuar...";
    std::cin.get();
}

int pedirEntero(const char* msg) {
    int n;
    while (true) {
        std::cout << msg;
        if (std::cin >> n) {
            limpiarEntrada();
            return n;
        }
        std::cout << "Ingresa un numero entero valido.\n";
        limpiarEntrada();
    }
}

double pedirMonto(const char* msg) {
    double m;
    while (true) {
        std::cout << msg;
        if (std::cin >> m) {
            limpiarEntrada();
            return m;
        }
        std::cout << "Ingresa un monto valido.\n";
        limpiarEntrada();
    }
}

void pedirTexto(const char* msg, char* destino, size_t tam) {
    while (true) {
        std::cout << msg;
        if (std::cin.getline(destino, static_cast<std::streamsize>(tam))) {
            if (!Validaciones::esVacioOSoloEspacios(destino)) return;
        } else {
            limpiarEntrada();
        }
        std::cout << "Este campo no puede quedar vacio.\n";
    }
}

// Permite conservar el valor actual si el usuario presiona Enter sin escribir nada
void pedirTextoOpcional(const char* msg, const char* valorActual, char* destino, size_t tam) {
    char linea[256];
    while (true) {
        std::cout << msg << " [actual: " << valorActual << " | Enter para conservar]: ";
        if (std::cin.getline(linea, sizeof(linea))) {
            if (linea[0] == '\0') {
                Validaciones::copiarTexto(destino, valorActual, tam);
                return;
            }
            if (!Validaciones::esVacioOSoloEspacios(linea)) {
                Validaciones::copiarTexto(destino, linea, tam);
                return;
            }
        } else {
            limpiarEntrada();
        }
        std::cout << "Entrada no valida. Escribe un nuevo valor o presiona Enter para conservar.\n";
    }
}

// Permite conservar el monto actual si el usuario presiona Enter o introduce un valor negativo
double pedirMontoOpcional(const char* msg, double valorActual) {
    char linea[64];
    while (true) {
        std::cout << msg << " [actual: " << valorActual << " | Enter o -1 para conservar]: ";
        if (std::cin.getline(linea, sizeof(linea))) {
            if (linea[0] == '\0' || Validaciones::esVacioOSoloEspacios(linea)) {
                return valorActual;
            }
            char* fin = nullptr;
            double val = std::strtod(linea, &fin);
            if (fin != linea && *fin == '\0') {
                if (val < 0.0) return valorActual;
                return val;
            }
        } else {
            limpiarEntrada();
        }
        std::cout << "Monto invalido. Ingresa un numero >= 0 o presiona Enter para conservar.\n";
    }
}

void obtenerFechaActual(char* destino, size_t tam) {
    std::time_t ahora = std::time(nullptr);
    std::tm* tmPtr = std::localtime(&ahora);
    if (tmPtr != nullptr) {
        std::strftime(destino, tam, "%Y-%m-%d", tmPtr);
    } else {
        Validaciones::copiarTexto(destino, "0000-00-00", tam);
    }
}

void obtenerFechaHoraActual(char* destino, size_t tam) {
    std::time_t ahora = std::time(nullptr);
    std::tm* tmPtr = std::localtime(&ahora);
    if (tmPtr != nullptr) {
        std::strftime(destino, tam, "%Y-%m-%d %H:%M:%S", tmPtr);
    } else {
        Validaciones::copiarTexto(destino, "0000-00-00 00:00:00", tam);
    }
}

void escaparCsv(const char* texto, std::string& salida) {
    salida.clear();
    if (texto == nullptr) return;
    for (size_t i = 0; texto[i] != '\0'; ++i) {
        if (texto[i] == '"') {
            salida.push_back('"');
        }
        salida.push_back(texto[i]);
    }
}

// Registra eventos historicos en archivo CSV con columna propia de fecha_hora legible
void registrarEventoCsv(const char* tipoEvento, const char* codigo, const char* detalle) {
    bool archivoExiste = false;
    {
        std::ifstream test(RUTA_LOG_CSV);
        archivoExiste = test.good();
    }

    std::ofstream log(RUTA_LOG_CSV, std::ios::app);
    if (!log.is_open()) return;

    if (!archivoExiste) {
        log << "fecha_hora,evento,codigo_rastreo,detalle\n";
    }

    char fechaHora[24];
    obtenerFechaHoraActual(fechaHora, sizeof(fechaHora));

    std::string detalleEscapado;
    escaparCsv(detalle, detalleEscapado);

    log << fechaHora << "," << tipoEvento << "," << codigo << ",\"" << detalleEscapado << "\"\n";
}

bool existeCodigoRastreo(const char* codigo) {
    std::ifstream f(RUTA_ENCOMIENDAS, std::ios::binary);
    if (!f.is_open()) return false;

    Encomienda enc;
    while (f.read(reinterpret_cast<char*>(&enc), sizeof(Encomienda))) {
        if (enc.estaActivo() && std::strcmp(enc.getCodigoRastreo(), codigo) == 0) {
            return true;
        }
    }
    return false;
}

int obtenerSiguienteIdEncomienda() {
    std::ifstream f(RUTA_ENCOMIENDAS, std::ios::binary);
    if (!f.is_open()) return 1;

    Encomienda enc;
    int maxId = 0;
    while (f.read(reinterpret_cast<char*>(&enc), sizeof(Encomienda))) {
        if (enc.getId() > maxId) {
            maxId = enc.getId();
        }
    }
    return maxId + 1;
}

// Genera codigo unico CR-XXX-### usando los ultimos 3 digitos de la cedula + aleatorio de 3 cifras
void generarCodigoRastreo(const char* cedula, char* salida, size_t tamSalida) {
    char digitosCedula[4];
    int idxDig = 0;
    size_t len = std::strlen(cedula);

    for (size_t i = len; i > 0 && idxDig < 3; --i) {
        unsigned char ch = static_cast<unsigned char>(cedula[i - 1]);
        if (std::isdigit(ch)) {
            digitosCedula[idxDig++] = static_cast<char>(ch);
        }
    }
    while (idxDig < 3) {
        digitosCedula[idxDig++] = '0';
    }
    digitosCedula[3] = '\0';

    char parteCedula[4];
    parteCedula[0] = digitosCedula[2];
    parteCedula[1] = digitosCedula[1];
    parteCedula[2] = digitosCedula[0];
    parteCedula[3] = '\0';

    while (true) {
        int azar = std::rand() % 1000;
        std::snprintf(salida, tamSalida, "CR-%s-%03d", parteCedula, azar);
        if (!existeCodigoRastreo(salida)) {
            return;
        }
    }
}

// ============================================================================
// PARTE 4: GESTION DE REGISTROS MAESTROS (FUNCIONALIDADES 1 A 4 EN .dat)
// ============================================================================

void verProporcion() {
    limpiarPantalla();
    dibujarRecuadro(14, 2, 52, 11);
    int c = 0, r = 0, s = 0;
    bool cumple = validarProporcion(RUTA_CLIENTES, RUTA_REPARTIDORES, RUTA_SUCURSALES, c, r, s);

    imprimirCentrado(3, "--- PROPORCION DE REGISTROS ACTIVOS ---");
    gotoxy(20, 5); std::cout << "Clientes:     " << c;
    gotoxy(20, 6); std::cout << "Repartidores: " << r;
    gotoxy(20, 7); std::cout << "Sucursales:   " << s;

    int linea = 9;
    gotoxy(20, linea++);
    if (cumple) {
        std::cout << "Estado: OK (clientes > repartidores > sucursales).";
    } else {
        std::cout << "Estado: NO CUMPLE aun.";
        if (r <= s) {
            gotoxy(20, linea++);
            std::cout << "-> Agrega al menos " << (s - r + 1) << " repartidor(es) mas.";
        }
        if (c <= r) {
            gotoxy(20, linea++);
            std::cout << "-> Agrega al menos " << (r - c + 1) << " cliente(s) mas.";
        }
    }
    gotoxy(4, 15);
    pausarConsola();
}

void mostrarCliente(const Cliente& c) {
    std::cout << "[" << c.getId() << "] " << c.getCedula() << " | " << c.getNombre()
              << " | Tel: " << c.getTelefono() << " | Dir: " << c.getDireccion() << "\n";
}

void agregarCliente() {
    limpiarPantalla();
    imprimirCentrado(2, "=== AGREGAR CLIENTE ===");
    gotoxy(6, 4);

    Cliente c;
    int id = pedirEntero("ID: ");
    if (!c.setId(id) || existeId<Cliente>(RUTA_CLIENTES, id)) {
        std::cout << "ID invalido o ya registrado.\n";
        pausarConsola();
        return;
    }

    char buf[120];
    pedirTexto("Cedula (ej. V-12345678): ", buf, sizeof(buf));
    if (!c.setCedula(buf) || existeCedula<Cliente>(RUTA_CLIENTES, c.getCedula())) {
        std::cout << "Cedula invalida o duplicada.\n";
        pausarConsola();
        return;
    }

    pedirTexto("Nombre: ", buf, sizeof(buf));
    if (!c.setNombre(buf)) {
        std::cout << "Nombre invalido (no debe contener numeros).\n";
        pausarConsola();
        return;
    }

    pedirTexto("Telefono: ", buf, sizeof(buf));
    if (!c.setTelefono(buf)) {
        std::cout << "Telefono invalido (solo digitos).\n";
        pausarConsola();
        return;
    }

    pedirTexto("Direccion principal: ", buf, sizeof(buf));
    if (!c.setDireccion(buf)) {
        std::cout << "Direccion invalida.\n";
        pausarConsola();
        return;
    }

    std::cout << (guardarRegistro(RUTA_CLIENTES, c) ? "Cliente guardado.\n" : "Error al guardar.\n");
    pausarConsola();
}

void listarClientes() {
    limpiarPantalla();
    std::ifstream f(RUTA_CLIENTES, std::ios::binary);
    if (!f.is_open()) {
        std::cout << "Sin registros de clientes.\n";
        pausarConsola();
        return;
    }
    Cliente c;
    bool alguno = false;
    std::cout << "\n--- Clientes ---\n";
    while (f.read(reinterpret_cast<char*>(&c), sizeof(Cliente))) {
        if (c.estaActivo()) {
            alguno = true;
            mostrarCliente(c);
        }
    }
    if (!alguno) std::cout << "No hay clientes activos.\n";
    pausarConsola();
}

void consultarCliente() {
    limpiarPantalla();
    std::cout << "1. Buscar por ID\n2. Buscar por Cedula\n";
    int op = pedirEntero("Opcion: ");
    std::ifstream f(RUTA_CLIENTES, std::ios::binary);
    if (!f.is_open()) {
        std::cout << "Sin registros de clientes.\n";
        pausarConsola();
        return;
    }

    Cliente c;
    bool encontrado = false;
    if (op == 1) {
        int id = pedirEntero("ID del cliente: ");
        while (f.read(reinterpret_cast<char*>(&c), sizeof(Cliente))) {
            if (c.estaActivo() && c.getId() == id) {
                mostrarCliente(c);
                encontrado = true;
                break;
            }
        }
    } else if (op == 2) {
        char ced[24];
        pedirTexto("Cedula del cliente: ", ced, sizeof(ced));
        while (f.read(reinterpret_cast<char*>(&c), sizeof(Cliente))) {
            if (c.estaActivo() && std::strcmp(c.getCedula(), ced) == 0) {
                mostrarCliente(c);
                encontrado = true;
                break;
            }
        }
    } else {
        std::cout << "Opcion invalida.\n";
        pausarConsola();
        return;
    }

    if (!encontrado) std::cout << "Cliente no encontrado.\n";
    pausarConsola();
}

// Edicion campo por campo conservando valores actuales al presionar Enter
void modificarCliente() {
    limpiarPantalla();
    imprimirCentrado(2, "=== MODIFICAR CLIENTE (CAMPO POR CAMPO) ===");
    gotoxy(6, 4);

    int id = pedirEntero("ID del cliente a modificar: ");
    int idx = buscarIndicePorId<Cliente>(RUTA_CLIENTES, id);
    if (idx < 0) {
        std::cout << "Cliente no encontrado.\n";
        pausarConsola();
        return;
    }

    Cliente c;
    if (!leerEnIndice(RUTA_CLIENTES, idx, c) || c.getId() != id) return;

    int campo = -1;
    do {
        limpiarPantalla();
        imprimirCentrado(2, "=== EDITAR CAMPOS DEL CLIENTE ===");
        gotoxy(6, 4);
        mostrarCliente(c);
        std::cout << "\n1. Cedula\n2. Nombre\n3. Telefono\n4. Direccion principal\n0. Guardar y salir\n";
        campo = pedirEntero("Seleccione campo a editar: ");

        char buf[120];
        switch (campo) {
            case 1: {
                pedirTextoOpcional("Nueva cedula", c.getCedula(), buf, sizeof(buf));
                if (!c.setCedula(buf) || existeCedula<Cliente>(RUTA_CLIENTES, c.getCedula(), id)) {
                    std::cout << "Cedula invalida o ya usada por otro cliente.\n";
                    pausarConsola();
                }
                break;
            }
            case 2: {
                pedirTextoOpcional("Nuevo nombre", c.getNombre(), buf, sizeof(buf));
                if (!c.setNombre(buf)) {
                    std::cout << "Nombre invalido.\n";
                    pausarConsola();
                }
                break;
            }
            case 3: {
                pedirTextoOpcional("Nuevo telefono", c.getTelefono(), buf, sizeof(buf));
                if (!c.setTelefono(buf)) {
                    std::cout << "Telefono invalido.\n";
                    pausarConsola();
                }
                break;
            }
            case 4: {
                pedirTextoOpcional("Nueva direccion", c.getDireccion(), buf, sizeof(buf));
                if (!c.setDireccion(buf)) {
                    std::cout << "Direccion invalida.\n";
                    pausarConsola();
                }
                break;
            }
            case 0: break;
            default:
                std::cout << "Opcion invalida.\n";
                pausarConsola();
                break;
        }
    } while (campo != 0);

    std::cout << (escribirEnIndice(RUTA_CLIENTES, idx, c) ? "Cliente actualizado.\n" : "Error al actualizar.\n");
    pausarConsola();
}

void eliminarCliente() {
    limpiarPantalla();
    int id = pedirEntero("ID del cliente a eliminar: ");
    std::cout << (eliminarPorId<Cliente>(RUTA_CLIENTES, id) ? "Cliente eliminado.\n" : "No se encontro el ID.\n");
    pausarConsola();
}

// Menu centrado con recuadro y gotoxy
void menuClientes() {
    int op = -1;
    do {
        limpiarPantalla();
        dibujarRecuadro(18, 2, 44, 12);
        imprimirCentrado(3, "--- GESTION DE CLIENTES ---");
        gotoxy(24, 5);  std::cout << "1. Agregar";
        gotoxy(24, 6);  std::cout << "2. Listar todos";
        gotoxy(24, 7);  std::cout << "3. Consultar por ID/Cedula";
        gotoxy(24, 8);  std::cout << "4. Modificar";
        gotoxy(24, 9);  std::cout << "5. Eliminar";
        gotoxy(24, 10); std::cout << "0. Volver";
        gotoxy(24, 12);
        op = pedirEntero("Opcion: ");
        switch (op) {
            case 1: agregarCliente(); break;
            case 2: listarClientes(); break;
            case 3: consultarCliente(); break;
            case 4: modificarCliente(); break;
            case 5: eliminarCliente(); break;
            case 0: break;
            default: std::cout << "Opcion invalida.\n"; pausarConsola(); break;
        }
    } while (op != 0);
}

void mostrarRepartidor(const Repartidor& r) {
    std::cout << "[" << r.getId() << "] " << r.getCedula() << " | " << r.getNombre()
              << " | Placa: " << r.getPlaca()
              << " | Estado: " << (r.estaDisponible() ? "Disponible" : "Ocupado")
              << " | Sucursal actual ID: " << r.getSucursalActualId()
              << " | Entregas: " << r.getEntregasCompletadas()
              << " | Calificacion: " << r.getCalificacionPromedio() << "\n";
}

void agregarRepartidor() {
    limpiarPantalla();
    imprimirCentrado(2, "=== AGREGAR REPARTIDOR ===");
    gotoxy(6, 4);

    Repartidor r;
    int id = pedirEntero("ID: ");
    if (!r.setId(id) || existeId<Repartidor>(RUTA_REPARTIDORES, id)) {
        std::cout << "ID invalido o duplicado.\n";
        pausarConsola();
        return;
    }

    char buf[80];
    pedirTexto("Cedula: ", buf, sizeof(buf));
    if (!r.setCedula(buf) || existeCedula<Repartidor>(RUTA_REPARTIDORES, r.getCedula())) {
        std::cout << "Cedula invalida o duplicada.\n";
        pausarConsola();
        return;
    }

    pedirTexto("Nombre: ", buf, sizeof(buf));
    if (!r.setNombre(buf)) {
        std::cout << "Nombre invalido.\n";
        pausarConsola();
        return;
    }

    pedirTexto("Placa de la moto: ", buf, sizeof(buf));
    if (!r.setPlaca(buf)) {
        std::cout << "Placa invalida (4 a 15 caracteres alfanumericos).\n";
        pausarConsola();
        return;
    }

    std::cout << (guardarRegistro(RUTA_REPARTIDORES, r) ? "Repartidor guardado.\n" : "Error al guardar.\n");
    pausarConsola();
}

void listarRepartidores() {
    limpiarPantalla();
    std::ifstream f(RUTA_REPARTIDORES, std::ios::binary);
    if (!f.is_open()) {
        std::cout << "Sin registros de repartidores.\n";
        pausarConsola();
        return;
    }
    Repartidor r;
    bool alguno = false;
    std::cout << "\n--- Repartidores ---\n";
    while (f.read(reinterpret_cast<char*>(&r), sizeof(Repartidor))) {
        if (r.estaActivo()) {
            alguno = true;
            mostrarRepartidor(r);
        }
    }
    if (!alguno) std::cout << "No hay repartidores activos.\n";
    pausarConsola();
}

void consultarRepartidor() {
    limpiarPantalla();
    int id = pedirEntero("ID del repartidor: ");
    int idx = buscarIndicePorId<Repartidor>(RUTA_REPARTIDORES, id);
    Repartidor r;
    if (idx >= 0 && leerEnIndice(RUTA_REPARTIDORES, idx, r)) {
        mostrarRepartidor(r);
    } else {
        std::cout << "Repartidor no encontrado.\n";
    }
    pausarConsola();
}

// Edicion campo por campo conservando valores actuales al presionar Enter
void modificarRepartidor() {
    limpiarPantalla();
    imprimirCentrado(2, "=== MODIFICAR REPARTIDOR (CAMPO POR CAMPO) ===");
    gotoxy(6, 4);

    int id = pedirEntero("ID del repartidor a modificar: ");
    int idx = buscarIndicePorId<Repartidor>(RUTA_REPARTIDORES, id);
    if (idx < 0) {
        std::cout << "Repartidor no encontrado.\n";
        pausarConsola();
        return;
    }

    Repartidor r;
    if (!leerEnIndice(RUTA_REPARTIDORES, idx, r) || r.getId() != id) return;

    int campo = -1;
    do {
        limpiarPantalla();
        imprimirCentrado(2, "=== EDITAR CAMPOS DEL REPARTIDOR ===");
        gotoxy(6, 4);
        mostrarRepartidor(r);
        std::cout << "\n1. Cedula\n2. Nombre\n3. Placa de la moto\n0. Guardar y salir\n";
        campo = pedirEntero("Seleccione campo a editar: ");

        char buf[80];
        switch (campo) {
            case 1: {
                pedirTextoOpcional("Nueva cedula", r.getCedula(), buf, sizeof(buf));
                if (!r.setCedula(buf) || existeCedula<Repartidor>(RUTA_REPARTIDORES, r.getCedula(), id)) {
                    std::cout << "Cedula invalida o duplicada.\n";
                    pausarConsola();
                }
                break;
            }
            case 2: {
                pedirTextoOpcional("Nuevo nombre", r.getNombre(), buf, sizeof(buf));
                if (!r.setNombre(buf)) {
                    std::cout << "Nombre invalido.\n";
                    pausarConsola();
                }
                break;
            }
            case 3: {
                pedirTextoOpcional("Nueva placa", r.getPlaca(), buf, sizeof(buf));
                if (!r.setPlaca(buf)) {
                    std::cout << "Placa invalida.\n";
                    pausarConsola();
                }
                break;
            }
            case 0: break;
            default:
                std::cout << "Opcion invalida.\n";
                pausarConsola();
                break;
        }
    } while (campo != 0);

    std::cout << (escribirEnIndice(RUTA_REPARTIDORES, idx, r) ? "Repartidor actualizado.\n" : "Error al actualizar.\n");
    pausarConsola();
}

void eliminarRepartidor() {
    limpiarPantalla();
    int id = pedirEntero("ID del repartidor a eliminar: ");
    std::cout << (eliminarPorId<Repartidor>(RUTA_REPARTIDORES, id) ? "Repartidor eliminado.\n" : "No se encontro el ID.\n");
    pausarConsola();
}

// Menu centrado con recuadro y gotoxy
void menuRepartidores() {
    int op = -1;
    do {
        limpiarPantalla();
        dibujarRecuadro(18, 2, 44, 12);
        imprimirCentrado(3, "--- GESTION DE REPARTIDORES ---");
        gotoxy(24, 5);  std::cout << "1. Agregar";
        gotoxy(24, 6);  std::cout << "2. Listar todos";
        gotoxy(24, 7);  std::cout << "3. Consultar por ID";
        gotoxy(24, 8);  std::cout << "4. Modificar";
        gotoxy(24, 9);  std::cout << "5. Eliminar";
        gotoxy(24, 10); std::cout << "0. Volver";
        gotoxy(24, 12);
        op = pedirEntero("Opcion: ");
        switch (op) {
            case 1: agregarRepartidor(); break;
            case 2: listarRepartidores(); break;
            case 3: consultarRepartidor(); break;
            case 4: modificarRepartidor(); break;
            case 5: eliminarRepartidor(); break;
            case 0: break;
            default: std::cout << "Opcion invalida.\n"; pausarConsola(); break;
        }
    } while (op != 0);
}

void mostrarSucursal(const Sucursal& s) {
    std::cout << "[" << s.getId() << "] " << s.getNombre()
              << " | Tarifa base: " << s.getTarifaBase()
              << " | Recibidos: " << s.getPaquetesRecibidos() << "\n";
}

void agregarSucursal() {
    limpiarPantalla();
    imprimirCentrado(2, "=== AGREGAR SUCURSAL / ZONA ===");
    gotoxy(6, 4);

    Sucursal s;
    int id = pedirEntero("ID de sucursal/zona: ");
    if (!s.setId(id) || existeId<Sucursal>(RUTA_SUCURSALES, id)) {
        std::cout << "ID invalido o duplicado.\n";
        pausarConsola();
        return;
    }

    char buf[60];
    pedirTexto("Nombre de sucursal/zona: ", buf, sizeof(buf));
    if (!s.setNombre(buf)) {
        std::cout << "Nombre invalido.\n";
        pausarConsola();
        return;
    }

    double tarifa = pedirMonto("Tarifa base de envio: ");
    if (!s.setTarifaBase(tarifa)) {
        std::cout << "Tarifa invalida.\n";
        pausarConsola();
        return;
    }

    std::cout << (guardarRegistro(RUTA_SUCURSALES, s) ? "Sucursal guardada.\n" : "Error al guardar.\n");
    pausarConsola();
}

void listarSucursales() {
    limpiarPantalla();
    std::ifstream f(RUTA_SUCURSALES, std::ios::binary);
    if (!f.is_open()) {
        std::cout << "Sin registros de sucursales.\n";
        pausarConsola();
        return;
    }
    Sucursal s;
    bool alguno = false;
    std::cout << "\n--- Sucursales / Zonas ---\n";
    while (f.read(reinterpret_cast<char*>(&s), sizeof(Sucursal))) {
        if (s.estaActivo()) {
            alguno = true;
            mostrarSucursal(s);
        }
    }
    if (!alguno) std::cout << "No hay sucursales activas.\n";
    pausarConsola();
}

void consultarSucursal() {
    limpiarPantalla();
    int id = pedirEntero("ID de sucursal/zona: ");
    int idx = buscarIndicePorId<Sucursal>(RUTA_SUCURSALES, id);
    Sucursal s;
    if (idx >= 0 && leerEnIndice(RUTA_SUCURSALES, idx, s)) {
        mostrarSucursal(s);
    } else {
        std::cout << "Sucursal no encontrada.\n";
    }
    pausarConsola();
}

// Edicion campo por campo conservando valores actuales al presionar Enter
void modificarSucursal() {
    limpiarPantalla();
    imprimirCentrado(2, "=== MODIFICAR SUCURSAL / ZONA (CAMPO POR CAMPO) ===");
    gotoxy(6, 4);

    int id = pedirEntero("ID de sucursal a modificar: ");
    int idx = buscarIndicePorId<Sucursal>(RUTA_SUCURSALES, id);
    if (idx < 0) {
        std::cout << "Sucursal no encontrada.\n";
        pausarConsola();
        return;
    }

    Sucursal s;
    if (!leerEnIndice(RUTA_SUCURSALES, idx, s) || s.getId() != id) return;

    int campo = -1;
    do {
        limpiarPantalla();
        imprimirCentrado(2, "=== EDITAR CAMPOS DE SUCURSAL / ZONA ===");
        gotoxy(6, 4);
        mostrarSucursal(s);
        std::cout << "\n1. Nombre de sucursal/zona\n2. Tarifa base de envio\n0. Guardar y salir\n";
        campo = pedirEntero("Seleccione campo a editar: ");

        char buf[60];
        switch (campo) {
            case 1: {
                pedirTextoOpcional("Nuevo nombre", s.getNombre(), buf, sizeof(buf));
                if (!s.setNombre(buf)) {
                    std::cout << "Nombre invalido.\n";
                    pausarConsola();
                }
                break;
            }
            case 2: {
                double tarifa = pedirMontoOpcional("Nueva tarifa base", s.getTarifaBase());
                if (!s.setTarifaBase(tarifa)) {
                    std::cout << "Tarifa invalida.\n";
                    pausarConsola();
                }
                break;
            }
            case 0: break;
            default:
                std::cout << "Opcion invalida.\n";
                pausarConsola();
                break;
        }
    } while (campo != 0);

    std::cout << (escribirEnIndice(RUTA_SUCURSALES, idx, s) ? "Sucursal actualizada.\n" : "Error al actualizar.\n");
    pausarConsola();
}

void eliminarSucursal() {
    limpiarPantalla();
    int id = pedirEntero("ID de sucursal a eliminar: ");
    std::cout << (eliminarPorId<Sucursal>(RUTA_SUCURSALES, id) ? "Sucursal eliminada.\n" : "No se encontro el ID.\n");
    pausarConsola();
}

// Menu centrado con recuadro y gotoxy
void menuSucursales() {
    int op = -1;
    do {
        limpiarPantalla();
        dibujarRecuadro(18, 2, 44, 12);
        imprimirCentrado(3, "--- GESTION DE SUCURSALES / ZONAS ---");
        gotoxy(24, 5);  std::cout << "1. Agregar";
        gotoxy(24, 6);  std::cout << "2. Listar todas";
        gotoxy(24, 7);  std::cout << "3. Consultar por ID";
        gotoxy(24, 8);  std::cout << "4. Modificar";
        gotoxy(24, 9);  std::cout << "5. Eliminar";
        gotoxy(24, 10); std::cout << "0. Volver";
        gotoxy(24, 12);
        op = pedirEntero("Opcion: ");
        switch (op) {
            case 1: agregarSucursal(); break;
            case 2: listarSucursales(); break;
            case 3: consultarSucursal(); break;
            case 4: modificarSucursal(); break;
            case 5: eliminarSucursal(); break;
            case 0: break;
            default: std::cout << "Opcion invalida.\n"; pausarConsola(); break;
        }
    } while (op != 0);
}

void mostrarTarifa(const TarifaPaquete& t) {
    std::cout << "[" << t.getId() << "] " << t.getDescripcion()
              << " | Recargo adicional: " << t.getRecargoAdicional() << "\n";
}

void agregarTarifaPaquete() {
    limpiarPantalla();
    imprimirCentrado(2, "=== AGREGAR TARIFA DE PAQUETE ===");
    gotoxy(6, 4);

    TarifaPaquete t;
    int id = pedirEntero("ID de categoria/tarifa: ");
    if (!t.setId(id) || existeId<TarifaPaquete>(RUTA_TARIFAS, id)) {
        std::cout << "ID invalido o duplicado.\n";
        pausarConsola();
        return;
    }

    char buf[60];
    pedirTexto("Descripcion (ej. Documentos, Paquete Pequeno, Caja Mediana): ", buf, sizeof(buf));
    if (!t.setDescripcion(buf)) {
        std::cout << "Descripcion invalida.\n";
        pausarConsola();
        return;
    }

    double recargo = pedirMonto("Recargo adicional: ");
    if (!t.setRecargoAdicional(recargo)) {
        std::cout << "Recargo invalido.\n";
        pausarConsola();
        return;
    }

    std::cout << (guardarRegistro(RUTA_TARIFAS, t) ? "Tarifa guardada.\n" : "Error al guardar.\n");
    pausarConsola();
}

void listarTarifasPaquete() {
    limpiarPantalla();
    std::ifstream f(RUTA_TARIFAS, std::ios::binary);
    if (!f.is_open()) {
        std::cout << "Sin registros de tarifas de paquete.\n";
        pausarConsola();
        return;
    }
    TarifaPaquete t;
    bool alguno = false;
    std::cout << "\n--- Tarifas por Peso / Tipo de Paquete ---\n";
    while (f.read(reinterpret_cast<char*>(&t), sizeof(TarifaPaquete))) {
        if (t.estaActivo()) {
            alguno = true;
            mostrarTarifa(t);
        }
    }
    if (!alguno) std::cout << "No hay tarifas activas.\n";
    pausarConsola();
}

void consultarTarifaPaquete() {
    limpiarPantalla();
    int id = pedirEntero("ID de categoria/tarifa: ");
    int idx = buscarIndicePorId<TarifaPaquete>(RUTA_TARIFAS, id);
    TarifaPaquete t;
    if (idx >= 0 && leerEnIndice(RUTA_TARIFAS, idx, t)) {
        mostrarTarifa(t);
    } else {
        std::cout << "Tarifa no encontrada.\n";
    }
    pausarConsola();
}

// Edicion campo por campo conservando valores actuales al presionar Enter
void modificarTarifaPaquete() {
    limpiarPantalla();
    imprimirCentrado(2, "=== MODIFICAR TARIFA DE PAQUETE (CAMPO POR CAMPO) ===");
    gotoxy(6, 4);

    int id = pedirEntero("ID de tarifa a modificar: ");
    int idx = buscarIndicePorId<TarifaPaquete>(RUTA_TARIFAS, id);
    if (idx < 0) {
        std::cout << "Tarifa no encontrada.\n";
        pausarConsola();
        return;
    }

    TarifaPaquete t;
    if (!leerEnIndice(RUTA_TARIFAS, idx, t) || t.getId() != id) return;

    int campo = -1;
    do {
        limpiarPantalla();
        imprimirCentrado(2, "=== EDITAR CAMPOS DE TARIFA DE PAQUETE ===");
        gotoxy(6, 4);
        mostrarTarifa(t);
        std::cout << "\n1. Descripcion\n2. Recargo adicional\n0. Guardar y salir\n";
        campo = pedirEntero("Seleccione campo a editar: ");

        char buf[60];
        switch (campo) {
            case 1: {
                pedirTextoOpcional("Nueva descripcion", t.getDescripcion(), buf, sizeof(buf));
                if (!t.setDescripcion(buf)) {
                    std::cout << "Descripcion invalida.\n";
                    pausarConsola();
                }
                break;
            }
            case 2: {
                double recargo = pedirMontoOpcional("Nuevo recargo adicional", t.getRecargoAdicional());
                if (!t.setRecargoAdicional(recargo)) {
                    std::cout << "Recargo invalido.\n";
                    pausarConsola();
                }
                break;
            }
            case 0: break;
            default:
                std::cout << "Opcion invalida.\n";
                pausarConsola();
                break;
        }
    } while (campo != 0);

    std::cout << (escribirEnIndice(RUTA_TARIFAS, idx, t) ? "Tarifa actualizada.\n" : "Error al actualizar.\n");
    pausarConsola();
}

void eliminarTarifaPaquete() {
    limpiarPantalla();
    int id = pedirEntero("ID de tarifa a eliminar: ");
    std::cout << (eliminarPorId<TarifaPaquete>(RUTA_TARIFAS, id) ? "Tarifa eliminada.\n" : "No se encontro el ID.\n");
    pausarConsola();
}

// Menu centrado con recuadro y gotoxy
void menuTarifasPaquete() {
    int op = -1;
    do {
        limpiarPantalla();
        dibujarRecuadro(18, 2, 44, 12);
        imprimirCentrado(3, "--- GESTION DE TARIFAS DE PAQUETE ---");
        gotoxy(24, 5);  std::cout << "1. Agregar";
        gotoxy(24, 6);  std::cout << "2. Listar todas";
        gotoxy(24, 7);  std::cout << "3. Consultar por ID";
        gotoxy(24, 8);  std::cout << "4. Modificar";
        gotoxy(24, 9);  std::cout << "5. Eliminar";
        gotoxy(24, 10); std::cout << "0. Volver";
        gotoxy(24, 12);
        op = pedirEntero("Opcion: ");
        switch (op) {
            case 1: agregarTarifaPaquete(); break;
            case 2: listarTarifasPaquete(); break;
            case 3: consultarTarifaPaquete(); break;
            case 4: modificarTarifaPaquete(); break;
            case 5: eliminarTarifaPaquete(); break;
            case 0: break;
            default: std::cout << "Opcion invalida.\n"; pausarConsola(); break;
        }
    } while (op != 0);
}

// Submenu de gestion centrado con recuadro y gotoxy
void submenuGestion() {
    int op = -1;
    do {
        limpiarPantalla();
        dibujarRecuadro(14, 2, 54, 12);
        imprimirCentrado(3, "=== GESTION DE REGISTROS (1 - 4) ===");
        gotoxy(18, 5);  std::cout << "1. Gestion de Clientes";
        gotoxy(18, 6);  std::cout << "2. Gestion de Repartidores";
        gotoxy(18, 7);  std::cout << "3. Gestion de Sucursales / Zonas";
        gotoxy(18, 8);  std::cout << "4. Gestion de Tarifas por Peso / Paquete";
        gotoxy(18, 9);  std::cout << "5. Ver proporcion (clientes > repartidores > sucursales)";
        gotoxy(18, 10); std::cout << "0. Volver";
        gotoxy(18, 12);
        op = pedirEntero("Opcion: ");

        switch (op) {
            case 1: menuClientes(); break;
            case 2: menuRepartidores(); break;
            case 3: menuSucursales(); break;
            case 4: menuTarifasPaquete(); break;
            case 5: verProporcion(); break;
            case 0: break;
            default: std::cout << "Opcion invalida.\n"; pausarConsola(); break;
        }
    } while (op != 0);
}

// ============================================================================
// PARTE 5: OPERACIONES DIARIAS (FUNCIONALIDADES 5 A 8)
// ============================================================================

// Funcionalidad 5 (inicio de dia): distribuye aleatoriamente repartidores activos en zonas
// y reinicia contadores diarios para la nueva jornada
void iniciarDiaRepartidores() {
    limpiarPantalla();
    imprimirCentrado(2, "=== INICIO DE JORNADA - DISTRIBUCION DE REPARTIDORES ===");
    gotoxy(6, 4);

    std::vector<int> idsSucursales;
    {
        std::ifstream fs(RUTA_SUCURSALES, std::ios::binary);
        Sucursal s;
        int idxSuc = 0;
        while (fs.read(reinterpret_cast<char*>(&s), sizeof(Sucursal))) {
            if (s.estaActivo()) {
                idsSucursales.push_back(s.getId());
                s.reiniciarContadorDia();
                escribirEnIndice(RUTA_SUCURSALES, idxSuc, s);
            }
            ++idxSuc;
        }
    }

    if (idsSucursales.empty()) {
        std::cout << "No hay sucursales activas para distribuir repartidores.\n";
        pausarConsola();
        return;
    }

    std::fstream fr(RUTA_REPARTIDORES, std::ios::binary | std::ios::in | std::ios::out);
    if (!fr.is_open()) {
        std::cout << "No se pudo abrir el archivo de repartidores.\n";
        pausarConsola();
        return;
    }

    Repartidor r;
    int indice = 0;
    int distribuidos = 0;

    while (fr.read(reinterpret_cast<char*>(&r), sizeof(Repartidor))) {
        if (r.estaActivo()) {
            int sucursalElegida = idsSucursales[static_cast<size_t>(std::rand()) % idsSucursales.size()];
            r.setDisponible(true);
            r.setSucursalActualId(sucursalElegida);
            r.reiniciarContadorDia();

            std::streampos posActual = fr.tellg();
            fr.seekp(static_cast<std::streamoff>(indice) * sizeof(Repartidor), std::ios::beg);
            fr.write(reinterpret_cast<const char*>(&r), sizeof(Repartidor));
            fr.seekg(posActual);

            std::cout << "Repartidor [" << r.getId() << "] " << r.getNombre()
                      << " -> Sucursal ID " << sucursalElegida << " (Disponible)\n";
            ++distribuidos;
        }
        ++indice;
    }

    if (distribuidos == 0) {
        std::cout << "No hay repartidores activos registrados.\n";
    } else {
        registrarEventoCsv("INICIO_DIA", "N/A", "Repartidores distribuidos aleatoriamente y contadores diarios reiniciados");
        std::cout << "Inicio de dia completado. Repartidores distribuidos: " << distribuidos << "\n";
    }
    pausarConsola();
}

// Funcionalidad 5 (registro y despacho): calcula costoTotal = tarifaBase(destino) + recargo(categoria)
// y genera codigo de rastreo unico. Si no hay repartidor disponible en origen, queda En espera.
void registrarYDespacharEncomienda() {
    limpiarPantalla();
    imprimirCentrado(2, "=== REGISTRO Y DESPACHO DE ENCOMIENDA ===");
    gotoxy(6, 4);

    char cedulaRemitente[24];
    pedirTexto("Cedula del cliente remitente: ", cedulaRemitente, sizeof(cedulaRemitente));
    if (!existeCedula<Cliente>(RUTA_CLIENTES, cedulaRemitente)) {
        std::cout << "No existe un cliente activo con esa cedula.\n";
        pausarConsola();
        return;
    }

    char destinatario[80];
    pedirTexto("Nombre del destinatario: ", destinatario, sizeof(destinatario));
    if (Validaciones::tieneDigitos(destinatario)) {
        std::cout << "Nombre de destinatario invalido (no debe contener numeros).\n";
        pausarConsola();
        return;
    }

    int idOrigen = pedirEntero("ID sucursal/zona de origen: ");
    int idxOrigen = buscarIndicePorId<Sucursal>(RUTA_SUCURSALES, idOrigen);
    if (idxOrigen < 0) {
        std::cout << "Sucursal de origen no encontrada o inactiva.\n";
        pausarConsola();
        return;
    }

    int idDestino = pedirEntero("ID sucursal/zona de destino: ");
    if (idOrigen == idDestino) {
        std::cout << "Error: la sucursal de origen y destino no pueden ser la misma.\n";
        pausarConsola();
        return;
    }

    int idxDestino = buscarIndicePorId<Sucursal>(RUTA_SUCURSALES, idDestino);
    if (idxDestino < 0) {
        std::cout << "Sucursal de destino no encontrada o inactiva.\n";
        pausarConsola();
        return;
    }

    int idTarifa = pedirEntero("ID de categoria / tarifa de paquete: ");
    int idxTarifa = buscarIndicePorId<TarifaPaquete>(RUTA_TARIFAS, idTarifa);
    if (idxTarifa < 0) {
        std::cout << "Categoria / tarifa no encontrada o inactiva.\n";
        pausarConsola();
        return;
    }

    Sucursal sucDestino;
    TarifaPaquete tarifa;
    if (!leerEnIndice(RUTA_SUCURSALES, idxDestino, sucDestino) || !leerEnIndice(RUTA_TARIFAS, idxTarifa, tarifa)) {
        std::cout << "Error al leer datos de destino o tarifa.\n";
        pausarConsola();
        return;
    }

    double costoTotal = sucDestino.getTarifaBase() + tarifa.getRecargoAdicional();

    char codigo[24];
    generarCodigoRastreo(cedulaRemitente, codigo, sizeof(codigo));

    char fechaHoy[12];
    obtenerFechaActual(fechaHoy, sizeof(fechaHoy));

    Encomienda enc;
    enc.setId(obtenerSiguienteIdEncomienda());
    enc.setCodigoRastreo(codigo);
    enc.setCedulaCliente(cedulaRemitente);
    enc.setDestinatario(destinatario);
    enc.setSucursalOrigenId(idOrigen);
    enc.setSucursalDestinoId(idDestino);
    enc.setTarifaId(idTarifa);
    enc.setCostoTotal(costoTotal);
    enc.setRepartidorId(-1);
    enc.setEstado("En espera");
    enc.setFechaRegistro(fechaHoy);

    if (!guardarRegistro(RUTA_ENCOMIENDAS, enc)) {
        std::cout << "Error al guardar la encomienda.\n";
        pausarConsola();
        return;
    }

    std::cout << "\nEncomienda registrada. Codigo de rastreo: " << codigo
              << " | Costo total: " << costoTotal << "\n";

    bool hayDisponibleEnOrigen = false;
    {
        std::ifstream fr(RUTA_REPARTIDORES, std::ios::binary);
        Repartidor r;
        while (fr.read(reinterpret_cast<char*>(&r), sizeof(Repartidor))) {
            if (r.estaActivo() && r.estaDisponible() && r.getSucursalActualId() == idOrigen) {
                hayDisponibleEnOrigen = true;
                break;
            }
        }
    }

    if (!hayDisponibleEnOrigen) {
        std::cout << "Aviso: no hay repartidor disponible en la sucursal de origen en este momento. "
                  << "Despacho inmediato negado; la encomienda queda En espera. Reintente en Asignacion de Repartidor mas tarde.\n";
        registrarEventoCsv("DESPACHO_ESPERA", codigo, "Negado por falta de repartidor disponible en origen; queda En espera");
    } else {
        std::cout << "Hay repartidor(es) disponible(s) en la sucursal de origen. "
                  << "Use la opcion 'Asignar repartidor a encomienda' para seleccionarlo.\n";
        registrarEventoCsv("REGISTRO_ENCOMIENDA", codigo, "Encomienda registrada y lista para asignacion de repartidor");
    }
    pausarConsola();
}

// Funcionalidad 6: el usuario ve repartidores disponibles en la zona de origen (nombre, placa, calificacion)
// y elige manualmente a cual asignar el paquete
void asignarRepartidorManual() {
    limpiarPantalla();
    imprimirCentrado(2, "=== ASIGNACION DE REPARTIDOR ===");
    gotoxy(6, 4);

    std::vector<int> indicesEnEspera;
    {
        std::ifstream fe(RUTA_ENCOMIENDAS, std::ios::binary);
        if (!fe.is_open()) {
            std::cout << "No hay encomiendas registradas.\n";
            pausarConsola();
            return;
        }
        Encomienda enc;
        int idx = 0;
        while (fe.read(reinterpret_cast<char*>(&enc), sizeof(Encomienda))) {
            if (enc.estaActivo() && std::strcmp(enc.getEstado(), "En espera") == 0) {
                indicesEnEspera.push_back(idx);
            }
            ++idx;
        }
    }

    if (indicesEnEspera.empty()) {
        std::cout << "No hay encomiendas en estado 'En espera' para asignar.\n";
        pausarConsola();
        return;
    }

    std::cout << "\n--- Encomiendas En espera ---\n";
    for (size_t i = 0; i < indicesEnEspera.size(); ++i) {
        Encomienda enc;
        if (leerEnIndice(RUTA_ENCOMIENDAS, indicesEnEspera[i], enc)) {
            std::cout << (i + 1) << ". Codigo: " << enc.getCodigoRastreo()
                      << " | Destinatario: " << enc.getDestinatario()
                      << " | Sucursal Origen ID: " << enc.getSucursalOrigenId()
                      << " | Costo: " << enc.getCostoTotal() << "\n";
        }
    }

    int selEnc = pedirEntero("Seleccione el numero de encomienda (0 para cancelar): ");
    if (selEnc == 0) return;
    if (selEnc < 1 || static_cast<size_t>(selEnc) > indicesEnEspera.size()) {
        std::cout << "Seleccion invalida.\n";
        pausarConsola();
        return;
    }

    int idxEnc = indicesEnEspera[static_cast<size_t>(selEnc) - 1];
    Encomienda enc;
    if (!leerEnIndice(RUTA_ENCOMIENDAS, idxEnc, enc)) return;

    std::vector<int> indicesCandidatos;
    {
        std::ifstream fr(RUTA_REPARTIDORES, std::ios::binary);
        if (!fr.is_open()) {
            std::cout << "No hay repartidores registrados.\n";
            pausarConsola();
            return;
        }
        Repartidor r;
        int idx = 0;
        while (fr.read(reinterpret_cast<char*>(&r), sizeof(Repartidor))) {
            if (r.estaActivo() && r.estaDisponible() && r.getSucursalActualId() == enc.getSucursalOrigenId()) {
                indicesCandidatos.push_back(idx);
            }
            ++idx;
        }
    }

    if (indicesCandidatos.empty()) {
        std::cout << "Despacho inmediato negado: no hay repartidores disponibles en la sucursal de origen (ID "
                  << enc.getSucursalOrigenId() << "). La encomienda permanece 'En espera'; reintente mas tarde.\n";
        registrarEventoCsv("ASIGNACION_NEGADA", enc.getCodigoRastreo(), "Sin repartidor disponible en sucursal origen");
        pausarConsola();
        return;
    }

    std::cout << "\n--- Repartidores disponibles en sucursal origen (ID " << enc.getSucursalOrigenId() << ") ---\n";
    for (size_t i = 0; i < indicesCandidatos.size(); ++i) {
        Repartidor r;
        if (leerEnIndice(RUTA_REPARTIDORES, indicesCandidatos[i], r)) {
            std::cout << (i + 1) << ". ID: " << r.getId()
                      << " | Nombre: " << r.getNombre()
                      << " | Placa: " << r.getPlaca()
                      << " | Calificacion promedio: " << r.getCalificacionPromedio() << "\n";
        }
    }

    int selRep = pedirEntero("Elija el numero del repartidor a asignar (0 para cancelar): ");
    if (selRep == 0) return;
    if (selRep < 1 || static_cast<size_t>(selRep) > indicesCandidatos.size()) {
        std::cout << "Seleccion de repartidor invalida.\n";
        pausarConsola();
        return;
    }

    int idxRep = indicesCandidatos[static_cast<size_t>(selRep) - 1];
    Repartidor rep;
    if (!leerEnIndice(RUTA_REPARTIDORES, idxRep, rep)) return;

    rep.setDisponible(false);
    escribirEnIndice(RUTA_REPARTIDORES, idxRep, rep);

    enc.setRepartidorId(rep.getId());
    enc.setEstado("En transito");
    escribirEnIndice(RUTA_ENCOMIENDAS, idxEnc, enc);

    std::cout << "Encomienda " << enc.getCodigoRastreo() << " asignada a " << rep.getNombre()
              << " (Placa: " << rep.getPlaca() << "). Estado actual: En transito.\n";

    char detalle[200];
    std::snprintf(detalle, sizeof(detalle), "Asignada a repartidor ID %d (%s, Placa %s)",
                  rep.getId(), rep.getNombre(), rep.getPlaca());
    registrarEventoCsv("ASIGNACION", enc.getCodigoRastreo(), detalle);
    pausarConsola();
}

// Cuenta encomiendas activas que siguen en estado "En espera"
int contarEncomiendasEnEspera() {
    std::ifstream fe(RUTA_ENCOMIENDAS, std::ios::binary);
    if (!fe.is_open()) return 0;

    Encomienda enc;
    int total = 0;
    while (fe.read(reinterpret_cast<char*>(&enc), sizeof(Encomienda))) {
        if (enc.estaActivo() && std::strcmp(enc.getEstado(), "En espera") == 0) {
            ++total;
        }
    }
    return total;
}

// Funcionalidad 7: cambia de En transito a Entregado o Devuelto, mueve repartidor a destino
// y lo vuelve a marcar Disponible (sin asignar en cascada, pero avisando si hay paquetes En espera)
void actualizarEstadoEncomienda() {
    limpiarPantalla();
    imprimirCentrado(2, "=== ACTUALIZACION DE ESTADO / ENTREGA ===");
    gotoxy(6, 4);

    char codigo[24];
    pedirTexto("Ingrese el codigo de rastreo: ", codigo, sizeof(codigo));

    std::fstream fe(RUTA_ENCOMIENDAS, std::ios::binary | std::ios::in | std::ios::out);
    if (!fe.is_open()) {
        std::cout << "No hay encomiendas registradas.\n";
        pausarConsola();
        return;
    }

    Encomienda enc;
    int idxEnc = -1;
    int pos = 0;
    while (fe.read(reinterpret_cast<char*>(&enc), sizeof(Encomienda))) {
        if (enc.estaActivo() && std::strcmp(enc.getCodigoRastreo(), codigo) == 0) {
            idxEnc = pos;
            break;
        }
        ++pos;
    }
    fe.close();

    if (idxEnc < 0) {
        std::cout << "No se encontro ninguna encomienda con ese codigo.\n";
        pausarConsola();
        return;
    }

    if (std::strcmp(enc.getEstado(), "En transito") != 0) {
        std::cout << "La encomienda esta en estado '" << enc.getEstado()
                  << "' y no se encuentra En transito.\n";
        pausarConsola();
        return;
    }

    std::cout << "Estado actual: En transito\n";
    std::cout << "1. Marcar como Entregado\n";
    std::cout << "2. Marcar como Devuelto\n";
    int decision = pedirEntero("Seleccione nuevo estado: ");

    if (decision != 1 && decision != 2) {
        std::cout << "Opcion invalida.\n";
        pausarConsola();
        return;
    }

    int idRep = enc.getRepartidorId();
    int idxRep = buscarIndicePorId<Repartidor>(RUTA_REPARTIDORES, idRep);
    Repartidor rep;
    bool tieneRep = (idxRep >= 0 && leerEnIndice(RUTA_REPARTIDORES, idxRep, rep));

    if (decision == 1) {
        double calif = pedirMonto("Califique la entrega del repartidor (1.0 a 5.0): ");
        while (calif < 1.0 || calif > 5.0) {
            std::cout << "Calificacion fuera de rango. Debe estar entre 1.0 y 5.0.\n";
            calif = pedirMonto("Califique la entrega del repartidor (1.0 a 5.0): ");
        }
        if (tieneRep) {
            rep.agregarCalificacion(calif);
            rep.sumarEntrega();
        }
        enc.setEstado("Entregado");

        int idxSucDest = buscarIndicePorId<Sucursal>(RUTA_SUCURSALES, enc.getSucursalDestinoId());
        Sucursal sucDest;
        if (idxSucDest >= 0 && leerEnIndice(RUTA_SUCURSALES, idxSucDest, sucDest)) {
            sucDest.sumarRecepcion();
            escribirEnIndice(RUTA_SUCURSALES, idxSucDest, sucDest);
        }
    } else {
        enc.setEstado("Devuelto");
    }

    if (tieneRep) {
        rep.setSucursalActualId(enc.getSucursalDestinoId());
        rep.setDisponible(true);
        escribirEnIndice(RUTA_REPARTIDORES, idxRep, rep);
    }

    escribirEnIndice(RUTA_ENCOMIENDAS, idxEnc, enc);
    std::cout << "Estado actualizado a: " << enc.getEstado()
              << ". Repartidor habilitado nuevamente en sucursal destino ID " << enc.getSucursalDestinoId() << ".\n";

    int pendientesEspera = contarEncomiendasEnEspera();
    if (pendientesEspera > 0) {
        std::cout << "Aviso: existen " << pendientesEspera
                  << " encomienda(s) en estado 'En espera' pendientes de asignar en Asignacion de Repartidor.\n";
    }

    registrarEventoCsv(decision == 1 ? "ENTREGADO" : "DEVUELTO", enc.getCodigoRastreo(), enc.getDestinatario());
    pausarConsola();
}

void consultarYMostrarEncomienda(const Encomienda& enc) {
    std::cout << "Codigo: " << enc.getCodigoRastreo()
              << " | Fecha: " << enc.getFechaRegistro()
              << " | Remitente CI: " << enc.getCedulaCliente()
              << " | Destinatario: " << enc.getDestinatario()
              << " | Origen ID: " << enc.getSucursalOrigenId()
              << " | Destino ID: " << enc.getSucursalDestinoId()
              << " | Costo: " << enc.getCostoTotal()
              << " | Repartidor ID: " << enc.getRepartidorId()
              << " | Estado actual: " << enc.getEstado() << "\n";
}

// Funcionalidad 8: consulta por codigo de rastreo o cedula del cliente y muestra historial en CSV + estado actual
void consultarRastreo() {
    limpiarPantalla();
    imprimirCentrado(2, "=== CONSULTA Y RASTREO DE ENCOMIENDAS ===");
    gotoxy(6, 4);

    std::cout << "1. Buscar por codigo de rastreo\n2. Buscar por cedula del cliente\n";
    int op = pedirEntero("Opcion: ");

    char criterio[80];
    if (op == 1) {
        pedirTexto("Codigo de rastreo: ", criterio, sizeof(criterio));
    } else if (op == 2) {
        pedirTexto("Cedula del cliente: ", criterio, sizeof(criterio));
    } else {
        std::cout << "Opcion invalida.\n";
        pausarConsola();
        return;
    }

    std::ifstream f(RUTA_ENCOMIENDAS, std::ios::binary);
    if (!f.is_open()) {
        std::cout << "No hay encomiendas registradas.\n";
        pausarConsola();
        return;
    }

    std::vector<std::string> codigosEncontrados;
    Encomienda enc;
    bool encontrada = false;
    while (f.read(reinterpret_cast<char*>(&enc), sizeof(Encomienda))) {
        if (!enc.estaActivo()) continue;
        bool coincide = (op == 1)
            ? (std::strcmp(enc.getCodigoRastreo(), criterio) == 0)
            : (std::strcmp(enc.getCedulaCliente(), criterio) == 0);

        if (coincide) {
            encontrada = true;
            consultarYMostrarEncomienda(enc);
            codigosEncontrados.push_back(enc.getCodigoRastreo());
        }
    }

    if (!encontrada) {
        std::cout << "No se encontraron encomiendas con ese criterio.\n";
        pausarConsola();
        return;
    }

    std::ifstream log(RUTA_LOG_CSV);
    if (log.is_open()) {
        std::string linea;
        bool cabecera = true;
        bool huboEventos = false;
        while (std::getline(log, linea)) {
            if (cabecera) {
                cabecera = false;
                continue;
            }
            for (const std::string& cod : codigosEncontrados) {
                if (linea.find("," + cod + ",") != std::string::npos) {
                    if (!huboEventos) {
                        std::cout << "  Historial de eventos (CSV):\n";
                        huboEventos = true;
                    }
                    std::cout << "    - " << linea << "\n";
                    break;
                }
            }
        }
    }
    pausarConsola();
}

// Submenu de operaciones diarias centrado con recuadro y gotoxy
void menuOperacionesDiarias() {
    int c = 0, r = 0, s = 0;
    if (!validarProporcion(RUTA_CLIENTES, RUTA_REPARTIDORES, RUTA_SUCURSALES, c, r, s)) {
        limpiarPantalla();
        dibujarRecuadro(10, 2, 62, 8);
        imprimirCentrado(3, "[ACCESO DENEGADO A OPERACIONES DIARIAS]");
        gotoxy(14, 5);
        std::cout << "Debe cumplirse la proporcion: Clientes (" << c << ") > Repartidores (" << r
                  << ") > Sucursales (" << s << ").";
        gotoxy(14, 6);
        std::cout << "Ajuste los registros en Gestion de Registros.";
        gotoxy(14, 8);
        pausarConsola();
        return;
    }

    int op = -1;
    do {
        limpiarPantalla();
        dibujarRecuadro(12, 2, 58, 12);
        imprimirCentrado(3, "=== OPERACIONES DIARIAS (5 - 8) ===");
        gotoxy(16, 5);  std::cout << "1. Comenzar el dia (distribuir repartidores al azar)";
        gotoxy(16, 6);  std::cout << "2. Registrar y despachar encomienda (Funcionalidad 5)";
        gotoxy(16, 7);  std::cout << "3. Asignar repartidor a encomienda en espera (Funcionalidad 6)";
        gotoxy(16, 8);  std::cout << "4. Actualizar estado / entrega de paquete (Funcionalidad 7)";
        gotoxy(16, 9);  std::cout << "5. Consulta y rastreo de encomiendas (Funcionalidad 8)";
        gotoxy(16, 10); std::cout << "0. Volver";
        gotoxy(16, 12);
        op = pedirEntero("Opcion: ");

        switch (op) {
            case 1: iniciarDiaRepartidores(); break;
            case 2: registrarYDespacharEncomienda(); break;
            case 3: asignarRepartidorManual(); break;
            case 4: actualizarEstadoEncomienda(); break;
            case 5: consultarRastreo(); break;
            case 0: break;
            default: std::cout << "Opcion invalida.\n"; pausarConsola(); break;
        }
    } while (op != 0);
}

// ============================================================================
// PARTE 6: CIERRE DE JORNADA (.txt) Y FUNCION PRINCIPAL (main)
// ============================================================================

struct ResumenRepartidor {
    int id;
    char nombre[80];
    int entregas;
};

void generarYMostrarReporteCierre() {
    limpiarPantalla();
    char fechaHoy[12];
    obtenerFechaActual(fechaHoy, sizeof(fechaHoy));

    double ingresosDia = 0.0;
    std::vector<Encomienda> pendientes;

    {
        std::ifstream fe(RUTA_ENCOMIENDAS, std::ios::binary);
        Encomienda enc;
        while (fe.read(reinterpret_cast<char*>(&enc), sizeof(Encomienda))) {
            if (!enc.estaActivo()) continue;
            if (std::strcmp(enc.getFechaRegistro(), fechaHoy) == 0 &&
                std::strcmp(enc.getEstado(), "Devuelto") != 0) {
                ingresosDia += enc.getCostoTotal();
            }
            if (std::strcmp(enc.getEstado(), "En transito") == 0 ||
                std::strcmp(enc.getEstado(), "En espera") == 0) {
                pendientes.push_back(enc);
            }
        }
    }

    std::vector<ResumenRepartidor> rankingRep;
    {
        std::ifstream fr(RUTA_REPARTIDORES, std::ios::binary);
        Repartidor r;
        while (fr.read(reinterpret_cast<char*>(&r), sizeof(Repartidor))) {
            if (r.estaActivo()) {
                ResumenRepartidor item;
                item.id = r.getId();
                Validaciones::copiarTexto(item.nombre, r.getNombre(), sizeof(item.nombre));
                item.entregas = r.getEntregasDia();
                rankingRep.push_back(item);
            }
        }
    }

    std::sort(rankingRep.begin(), rankingRep.end(),
              [](const ResumenRepartidor& a, const ResumenRepartidor& b) {
                  return a.entregas > b.entregas;
              });

    std::vector<Sucursal> sucursales;
    {
        std::ifstream fs(RUTA_SUCURSALES, std::ios::binary);
        Sucursal s;
        while (fs.read(reinterpret_cast<char*>(&s), sizeof(Sucursal))) {
            if (s.estaActivo()) {
                sucursales.push_back(s);
            }
        }
    }

    std::sort(sucursales.begin(), sucursales.end(),
              [](const Sucursal& a, const Sucursal& b) {
                  return a.getRecibidosDia() > b.getRecibidosDia();
              });

    std::ofstream rep(RUTA_CIERRE_TXT);
    auto escribirAmbos = [&](const std::string& linea) {
        std::cout << linea;
        if (rep.is_open()) rep << linea;
    };

    escribirAmbos("\n========================================\n");
    escribirAmbos("   REPORTE DE CIERRE DE JORNADA - FLASHENVIOS\n");
    escribirAmbos("========================================\n");

    char bufFecha[64];
    std::snprintf(bufFecha, sizeof(bufFecha), "Fecha de jornada: %s\n", fechaHoy);
    escribirAmbos(bufFecha);

    char bufIngresos[128];
    std::snprintf(bufIngresos, sizeof(bufIngresos), "Total de ingresos recaudados en el dia: %.2f\n\n", ingresosDia);
    escribirAmbos(bufIngresos);

    escribirAmbos("Top 3 repartidores con mayor cantidad de entregas:\n");
    size_t limiteRep = std::min<size_t>(3, rankingRep.size());
    if (limiteRep == 0) {
        escribirAmbos("  Sin repartidores activos.\n");
    } else {
        for (size_t i = 0; i < limiteRep; ++i) {
            char lineaRep[160];
            std::snprintf(lineaRep, sizeof(lineaRep), "  %zu. [%d] %s - Entregas: %d\n",
                          i + 1, rankingRep[i].id, rankingRep[i].nombre, rankingRep[i].entregas);
            escribirAmbos(lineaRep);
        }
    }

    escribirAmbos("\nZonas / sucursales con mayor demanda de recepcion:\n");
    if (sucursales.empty()) {
        escribirAmbos("  Sin sucursales activas.\n");
    } else {
        for (size_t i = 0; i < sucursales.size(); ++i) {
            char lineaSuc[160];
            std::snprintf(lineaSuc, sizeof(lineaSuc), "  %zu. [%d] %s - Recibidos: %d\n",
                          i + 1, sucursales[i].getId(), sucursales[i].getNombre(), sucursales[i].getRecibidosDia());
            escribirAmbos(lineaSuc);
        }
    }

    escribirAmbos("\nEncomiendas pendientes (En transito o En espera):\n");
    if (pendientes.empty()) {
        escribirAmbos("  No hay encomiendas pendientes.\n");
    } else {
        for (size_t i = 0; i < pendientes.size(); ++i) {
            char lineaPend[220];
            std::snprintf(lineaPend, sizeof(lineaPend), "  - %s | Estado: %s | Destinatario: %s | Costo: %.2f\n",
                          pendientes[i].getCodigoRastreo(),
                          pendientes[i].getEstado(),
                          pendientes[i].getDestinatario(),
                          pendientes[i].getCostoTotal());
            escribirAmbos(lineaPend);
        }
    }

    escribirAmbos("========================================\n");
    if (rep.is_open()) {
        rep.close();
        std::cout << "Archivo generado: " << RUTA_CIERRE_TXT << "\n";
    }

    registrarEventoCsv("CIERRE_JORNADA", "N/A", "Reporte de cierre generado");
}

// Menu principal centrado con recuadro y gotoxy
int main() {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    int op = -1;
    do {
        limpiarPantalla();
        dibujarRecuadro(16, 2, 48, 12);
        imprimirCentrado(3, "==============================");
        imprimirCentrado(4, "         FLASHENVIOS");
        imprimirCentrado(5, "==============================");
        gotoxy(22, 7);  std::cout << "1. Gestion de registros (1 - 4)";
        gotoxy(22, 8);  std::cout << "2. Operaciones diarias (5 - 8)";
        gotoxy(22, 9);  std::cout << "0. Finalizar dia y generar reporte";
        gotoxy(22, 11);
        op = pedirEntero("Opcion: ");

        switch (op) {
            case 1: submenuGestion(); break;
            case 2: menuOperacionesDiarias(); break;
            case 0: generarYMostrarReporteCierre(); break;
            default: std::cout << "Opcion invalida.\n"; pausarConsola(); break;
        }
    } while (op != 0);

    return 0;
}