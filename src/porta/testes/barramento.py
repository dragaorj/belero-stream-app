# Um portal e um gerenciador de arquivos de mentira num barramento só do teste. Diz "escuro" e anota o arquivo pedido.
import sys, dbus, dbus.service, dbus.mainloop.glib
from gi.repository import GLib
dbus.mainloop.glib.DBusGMainLoop(set_as_default=True)
b = dbus.SessionBus()
class P(dbus.service.Object):
    @dbus.service.method('org.freedesktop.portal.Settings', 'ss', 'v')
    def Read(self, a, k):
        assert (a, k) == ('org.freedesktop.appearance', 'color-scheme')
        return dbus.UInt32(int(sys.argv[2]), variant_level=2)
class F(dbus.service.Object):
    @dbus.service.method('org.freedesktop.FileManager1', 'ass', '')
    def ShowItems(self, l, s): open(sys.argv[1] + '/mostrou', 'w').write('|'.join(l) + '\n')
n = [dbus.service.BusName(x, b) for x in ('org.freedesktop.portal.Desktop', 'org.freedesktop.FileManager1')]
P(b, '/org/freedesktop/portal/desktop'); F(b, '/org/freedesktop/FileManager1')
open(sys.argv[1] + '/pronto', 'w').close()
GLib.timeout_add_seconds(20, lambda: sys.exit())
GLib.MainLoop().run()
