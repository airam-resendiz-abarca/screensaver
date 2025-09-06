#include <iostream>
#include <dbus/dbus.h>
#include <string>
#include <unistd.h>

using namespace std;

string formatDuration(long long usec) {
    long long sec = usec / 1000000;
    int min = sec / 60;
    int s = sec % 60;
    char buf[32];
    snprintf(buf, sizeof(buf), "%02d:%02d", min, s);
    return string(buf);
}

struct PlayerState {
    string lastTitle;
};

void parseMetadata(DBusMessageIter *variant, PlayerState &state) {
    string title;
    long long length = 0;

    if (dbus_message_iter_get_arg_type(variant) == DBUS_TYPE_VARIANT) {
        DBusMessageIter array;
        dbus_message_iter_recurse(variant, &array);

        if (dbus_message_iter_get_arg_type(&array) == DBUS_TYPE_ARRAY) {
            DBusMessageIter dict;
            dbus_message_iter_recurse(&array, &dict);

            while (dbus_message_iter_get_arg_type(&dict) == DBUS_TYPE_DICT_ENTRY) {
                DBusMessageIter entry;
                dbus_message_iter_recurse(&dict, &entry);

                const char* key;
                dbus_message_iter_get_basic(&entry, &key);

                dbus_message_iter_next(&entry); // valor
                DBusMessageIter val;
                dbus_message_iter_recurse(&entry, &val);

                if (string(key) == "xesam:title") {
                    const char* t;
                    dbus_message_iter_get_basic(&val, &t);
                    title = t;
                } else if (string(key) == "mpris:length") {
                    dbus_message_iter_get_basic(&val, &length);
                }

                dbus_message_iter_next(&dict);
            }
        }
    }

    if (!title.empty() && title != state.lastTitle) {
        cout << "🎵 Nueva canción/video: " << title << endl;
        if (length > 0)
            cout << "   ⏱️ Duración: " << formatDuration(length) << endl;
        state.lastTitle = title;
    }
}

void parsePlaybackStatus(DBusMessageIter *variant) {
    if (dbus_message_iter_get_arg_type(variant) == DBUS_TYPE_VARIANT) {
        DBusMessageIter inner;
        dbus_message_iter_recurse(variant, &inner);
        if (dbus_message_iter_get_arg_type(&inner) == DBUS_TYPE_STRING) {
            const char* status;
            dbus_message_iter_get_basic(&inner, &status);
            cout << "   ▶ Estado: " << status << endl;
        }
    }
}

int main() {
    DBusError err;
    dbus_error_init(&err);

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

    // Suscripción global a PropertiesChanged
    dbus_bus_add_match(conn,
        "type='signal',interface='org.freedesktop.DBus.Properties',member='PropertiesChanged'",
        &err);
    dbus_connection_flush(conn);

    cout << "[+] Escuchando cambios en MPRIS..." << endl;

    PlayerState state;

    while (true) {
        dbus_connection_read_write(conn, -1);
        DBusMessage* msg = dbus_connection_pop_message(conn);
        if (!msg) continue;

        if (dbus_message_is_signal(msg,
                                   "org.freedesktop.DBus.Properties",
                                   "PropertiesChanged")) {
            const char* iface;
            DBusMessageIter args;
            dbus_message_iter_init(msg, &args);
            dbus_message_iter_get_basic(&args, &iface);

            if (string(iface) == "org.mpris.MediaPlayer2.Player") {
                dbus_message_iter_next(&args); // dict propiedades
                DBusMessageIter changedProps;
                dbus_message_iter_recurse(&args, &changedProps);

                while (dbus_message_iter_get_arg_type(&changedProps) == DBUS_TYPE_DICT_ENTRY) {
                    DBusMessageIter entry;
                    dbus_message_iter_recurse(&changedProps, &entry);

                    const char* key;
                    dbus_message_iter_get_basic(&entry, &key);

                    dbus_message_iter_next(&entry); // variante
                    if (string(key) == "Metadata") {
                        parseMetadata(&entry, state);
                    } else if (string(key) == "PlaybackStatus") {
                        parsePlaybackStatus(&entry);
                    }

                    dbus_message_iter_next(&changedProps);
                }
            }
        }

        dbus_message_unref(msg);
    }

    return 0;
}
