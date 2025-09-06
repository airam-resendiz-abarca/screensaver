#include <iostream>
#include <vector>
#include <string>
#include <dirent.h>
#include <fstream>
#include <sys/types.h>
#include <linux/input.h>
#include <fcntl.h>
#include <unistd.h>
#include <thread>
#include <cstring>
#include <array>
#include <memory>


// D-Bus
#include <dbus/dbus.h>

using namespace std;

struct Evento {
    string path;
    string nombre;
};

// Lista todos los events válidos
vector<Evento> listarEventosValidos() {
    vector<Evento> eventos;
    const char* path = "/dev/input/";
    DIR* dir = opendir(path);
    if (!dir) {
        perror("No se pudo abrir /dev/input/");
        return eventos;
    }

    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        string name(entry->d_name);
        if (name.find("event") == 0) {
            string nombrePath = string("/sys/class/input/") + name + "/device/name";
            ifstream f(nombrePath);
            if (f.is_open()) {
                string nombre;
                getline(f, nombre);
                if (!nombre.empty()) {
                    eventos.push_back({string(path) + name, nombre});
                }
            }
        }
    }
    closedir(dir);
    return eventos;
}

// Escuchar cada dispositivo
void escucharDispositivo(Evento ev) {
    int fd = open(ev.path.c_str(), O_RDONLY);
    if (fd < 0) {
        cerr << "No se pudo abrir " << ev.path << endl;
        return;
    }

    cout << "[+] Escuchando " << ev.nombre << " en " << ev.path << endl;

    struct input_event ie;
    while (true) {
        ssize_t n = read(fd, &ie, sizeof(ie));
        if (n == sizeof(ie)) {
            if (ie.type == EV_KEY && ie.value == 1) {
                cout << ev.nombre << " (" << ev.path << ") -> Tecla/Boton presionado, code=" << ie.code << endl;
            }
            else if (ie.type == EV_REL && (ie.code == REL_X || ie.code == REL_Y)) {
                cout << ev.nombre << " (" << ev.path << ") -> Movimiento ratón: "
                     << (ie.code == REL_X ? "dx" : "dy") << "=" << ie.value << endl;
            }
        }
    }
    close(fd);
}

void configurarDBusEnv() {
    const char* dbusEnv = getenv("DBUS_SESSION_BUS_ADDRESS");
    if (dbusEnv && *dbusEnv) {
        std::cout << "[+] Usando DBUS_SESSION_BUS_ADDRESS existente: " << dbusEnv << std::endl;
    } else {
        // Si no existe, lo construimos con el UID
        uid_t uid = getuid();
        if(uid == 0){
            // Si estamos con sudo, intentamos usar el UID real del usuario
            const char* sudoUid = getenv("SUDO_UID");
            uid_t uid = sudoUid ? atoi(sudoUid) : getuid();

            std::string busPath = "unix:path=/run/user/" + std::to_string(uid) + "/bus";
            setenv("DBUS_SESSION_BUS_ADDRESS", busPath.c_str(), 1);
            std::cout << "[+] Configurado DBUS_SESSION_BUS_ADDRESS como: " << busPath << std::endl;
        }else{
            std::string busPath = "unix:path=/run/user/" + std::to_string(uid) + "/bus";
            setenv("DBUS_SESSION_BUS_ADDRESS", busPath.c_str(), 1);
            std::cout << "[+] DBUS_SESSION_BUS_ADDRESS no encontrado, configurado como: " << busPath << std::endl;
        }
    }
}

// Hilo para multimedia vía D-Bus (MPRIS)
void escucharMultimedia() {
    const char* user = getenv("SUDO_USER");
    std::string cmd = "sudo -E -u  ";
    cmd += user;
    cmd += "  python3 -u ";
    cmd += "   /media/aritagamer/Escuela/programacion/ScreenSAVER/dbus-test.py   ";

    cout << "[*] Ejecutando script Python para multimedia: " << cmd << endl;
    configurarDBusEnv();

    char buffer[128];
    FILE* pPipe;

    pPipe = popen(cmd.c_str(), "r");

    if(pPipe == nullptr) {
        cerr << "Error al ejecutar el script Python." << endl;
        return;
    }
    cout<<"[+] Escuchando multimedia vía D-Bus..." << endl;
    while (fgets(buffer, sizeof(buffer), pPipe) != NULL) {
        
        cout << "C++ recibió: " << buffer;
    }
    cout<<"[-] Fin de la escucha multimedia." << endl;
    pclose(pPipe);
}



int main() {
    auto eventos = listarEventosValidos();
    cout << "Dispositivos detectados:" << endl;
    for (auto& e : eventos) {
        cout << " - " << e.path << " -> " << e.nombre << endl;
    }

    vector<thread> hilos;

    // Un hilo por cada dispositivo
    for (auto& e : eventos) {
        hilos.emplace_back(escucharDispositivo, e);
    }

    // Un hilo extra para multimedia
    hilos.emplace_back(escucharMultimedia);

    for (auto& t : hilos) {
        t.join();
    }

    return 0;
}
