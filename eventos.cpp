#include <iostream>
#include <dbus/dbus.h>
#include <string>
#include <vector>

using namespace std;

// Función auxiliar para convertir microsegundos a mm:ss
string formatDuration(long long usec) {
    long long sec = usec / 1000000;
    int min = sec / 60;
    int s = sec % 60;
    char buf[32];
    snprintf(buf, sizeof(buf), "%02d:%02d", min, s);
    return string(buf);
}

int main() {
    DBusError err;
    dbus_error_init(&err);

    // Conexión al bus de sesión
    DBusConnection* conn = dbus_bus_get(DBUS_BUS_SESSION, &err);
    if (dbus_error_is_set(&err)) {
        cerr << "Error D-Bus: " << err.message << endl;
        dbus_error_free(&err);
        return 1;
    }
    if (!conn) {
        cerr << "No se pudo conectar a D-Bus" << endl;
        return 1;
    }

    // Listar servicios registrados en D-Bus
    DBusMessage* msg = dbus_message_new_method_call(
        "org.freedesktop.DBus",        // destino
        "/org/freedesktop/DBus",       // path
        "org.freedesktop.DBus",        // interfaz
        "ListNames");                  // método
    DBusMessage* reply = dbus_connection_send_with_reply_and_block(conn, msg, -1, &err);
    dbus_message_unref(msg);

    if (dbus_error_is_set(&err)) {
        cerr << "Error ListNames: " << err.message << endl;
        dbus_error_free(&err);
        return 1;
    }

    // Leer la lista de nombres
    DBusMessageIter args;
    dbus_message_iter_init(reply, &args);
    if (dbus_message_iter_get_arg_type(&args) == DBUS_TYPE_ARRAY) {
        DBusMessageIter sub;
        dbus_message_iter_recurse(&args, &sub);

        while (dbus_message_iter_get_arg_type(&sub) == DBUS_TYPE_STRING) {
            const char* name;
            dbus_message_iter_get_basic(&sub, &name);

            // Filtrar solo los MPRIS
            if (string(name).find("org.mpris.MediaPlayer2.") == 0) {
                cout << "[+] Player detectado: " << name << endl;

                // Pedir Metadata
                DBusMessage* msg2 = dbus_message_new_method_call(
                    name, "/org/mpris/MediaPlayer2",
                    "org.freedesktop.DBus.Properties", "Get");
                const char* iface = "org.mpris.MediaPlayer2.Player";
                const char* prop = "Metadata";
                DBusMessageIter args2;
                dbus_message_iter_init_append(msg2, &args2);
                dbus_message_iter_append_basic(&args2, DBUS_TYPE_STRING, &iface);
                dbus_message_iter_append_basic(&args2, DBUS_TYPE_STRING, &prop);

                DBusMessage* reply2 = dbus_connection_send_with_reply_and_block(conn, msg2, -1, &err);
                dbus_message_unref(msg2);

                if (reply2) {
                    DBusMessageIter iter;
                    dbus_message_iter_init(reply2, &iter);

                    // El valor es una variante que contiene un dict
                    if (dbus_message_iter_get_arg_type(&iter) == DBUS_TYPE_VARIANT) {
                        DBusMessageIter variant;
                        dbus_message_iter_recurse(&iter, &variant);

                        if (dbus_message_iter_get_arg_type(&variant) == DBUS_TYPE_ARRAY) {
                            DBusMessageIter dict;
                            dbus_message_iter_recurse(&variant, &dict);

                            while (dbus_message_iter_get_arg_type(&dict) == DBUS_TYPE_DICT_ENTRY) {
                                DBusMessageIter entry;
                                dbus_message_iter_recurse(&dict, &entry);

                                const char* key;
                                dbus_message_iter_get_basic(&entry, &key);

                                dbus_message_iter_next(&entry); // valor
                                if (string(key) == "xesam:title") {
                                    DBusMessageIter val;
                                    dbus_message_iter_recurse(&entry, &val);
                                    const char* title;
                                    dbus_message_iter_get_basic(&val, &title);
                                    cout << "   🎵 Título: " << title << endl;
                                } else if (string(key) == "mpris:length") {
                                    DBusMessageIter val;
                                    dbus_message_iter_recurse(&entry, &val);
                                    long long length;
                                    dbus_message_iter_get_basic(&val, &length);
                                    cout << "   ⏱️ Duración: " << formatDuration(length) << endl;
                                }

                                dbus_message_iter_next(&dict);
                            }
                        }
                    }
                    dbus_message_unref(reply2);
                }
            }
            dbus_message_iter_next(&sub);
        }
    }
    dbus_message_unref(reply);

    return 0;
}
