import dbus
import time

MPRIS_PREFIX = "org.mpris.MediaPlayer2."

def get_players():
    """Devuelve proxies de reproductores activos."""
    session_bus = dbus.SessionBus()
    names = session_bus.list_names()
    players = []
    for name in names:
        if name.startswith(MPRIS_PREFIX):
            try:
                proxy = session_bus.get_object(name, "/org/mpris/MediaPlayer2")
                player = dbus.Interface(proxy, "org.freedesktop.DBus.Properties")
                players.append((name, player))
            except dbus.DBusException:
                pass
    return players

def check_playback():
    """Consulta cada 2 segundos si hay reproducción."""
    while True:
        players = get_players()
        active = []
        for name, player in players:
            try:
                status = player.Get("org.mpris.MediaPlayer2.Player", "PlaybackStatus")
                if status == "Playing":
                    active.append(name)
            except dbus.DBusException:
                pass
        if active:
            print("Reproduciendo:", active)
        else:
            print("Nada en reproducción")
        time.sleep(2)

if __name__ == "__main__":
    check_playback()
