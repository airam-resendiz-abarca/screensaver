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

    for (auto& t : hilos) {
        t.join();
    }

    return 0;
}
