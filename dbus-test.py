#!/usr/bin/env python3
import dbus
import dbus.mainloop.glib
from gi.repository import GLib
import os

# Inicializar el loop principal de DBus
dbus.mainloop.glib.DBusGMainLoop(set_as_default=True)
loop = GLib.MainLoop()

# Función para imprimir estado y detalles
def on_properties_changed(interface, changed, invalidated):

    
    if 'PlaybackStatus' in changed:
        print(f"Estado: {changed['PlaybackStatus']}",flush=True)
    elif 'Metadata' in changed:
        metadata = changed['Metadata']
        title = metadata.get('xesam:title', 'Desconocido')
        artist = metadata.get('xesam:artist', ['Desconocido'])[0]
        length = metadata.get('mpris:length', 0)  # en microsegundos
        length_sec = length / 1_000_000
        print(f"Reproduciendo: {title} - {artist} ({int(length_sec//60)}:{int(length_sec%60):02d})",flush=True)
    else:
        return
    
    open("log.txt", "a").write(str(changed) + "\n")

# Conectarse a la sesión DBus
session_bus_address = os.environ.get("DBUS_SESSION_BUS_ADDRESS")
print(f"Usando DBUS_SESSION_BUS_ADDRESS: {session_bus_address}",flush=True)
bus = dbus.SessionBus()
# Buscar todos los reproductores MPRIS activos
for service in bus.list_names():
    if service.startswith('org.mpris.MediaPlayer2.'):
        try:
            player = bus.get_object(service, '/org/mpris/MediaPlayer2')
            player_iface = dbus.Interface(player, 'org.freedesktop.DBus.Properties')
            
            # Imprimir estado inicial
            props = player_iface.GetAll('org.mpris.MediaPlayer2.Player')
            on_properties_changed(None, props, None)
            
            # Conectar señal
            player_iface.connect_to_signal('PropertiesChanged', on_properties_changed)
            print(f"Escuchando cambios en: {service}",flush=True)
        except Exception as e:
            print(f"No se pudo conectar a {service}: {e}",flush=True)

# Ejecutar loop
loop.run()
