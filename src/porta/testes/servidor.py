# Servidores de mentira, só em 127.0.0.1: HTTP, o mesmo com certificado sem assinatura, e um chat. Escreve as três portas e espera.
import http.server, socket, socketserver, ssl, subprocess, sys, threading, time, os
class H(http.server.BaseHTTPRequestHandler):
    protocol_version = 'HTTP/1.1'
    def log_message(self, *a): pass
    def out(self, code, b=b'', **h):
        self.send_response(code)
        for k, v in h.items(): self.send_header(k, v)
        if code != 204: self.send_header('Content-Length', str(len(b)))
        self.end_headers(); self.wfile.write(b)
    def go(self):
        body = self.rfile.read(int(self.headers.get('Content-Length') or 0)); p = self.path
        if p.startswith('/eco'): self.out(200, (f'{self.command} {p}\n' + ''.join(f'{k.lower()}: {v}\n' for k, v in self.headers.items()) + '\n').encode() + body)
        elif p == '/204': self.out(204)
        elif p == '/vai': self.out(302, Location='/eco')
        elif p == '/arquivo': self.out(302, Location='file:///etc/hostname')
        elif p == '/grande': self.out(200, b'g' * 1000000)
        elif p in ('/infinito', '/lento'):
            self.close_connection = True
            self.send_response(200); self.end_headers()
            try:
                while p == '/infinito': self.wfile.write(b'z' * 65536)
                time.sleep(8)
            except OSError: pass
        else: self.out(404, b'nao tem')
    do_GET = do_POST = do_PATCH = do_DELETE = do_PUT = go
class S(socketserver.ThreadingMixIn, http.server.HTTPServer):
    daemon_threads = True
    def handle_error(self, *a): pass
d = sys.argv[1]
subprocess.run(['openssl', 'req', '-x509', '-newkey', 'rsa:2048', '-nodes', '-keyout', d + '/k.pem', '-out', d + '/c.pem', '-days', '2', '-subj', '/CN=127.0.0.1', '-addext', 'subjectAltName=IP:127.0.0.1'], check=True, capture_output=True)
a = S(('127.0.0.1', 0), H); b = S(('127.0.0.1', 0), H)
c = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER); c.load_cert_chain(d + '/c.pem', d + '/k.pem'); b.socket = c.wrap_socket(b.socket, server_side=True)
i = socket.create_server(('127.0.0.1', 0))
def irc(s):
    b = b''
    try:
        while b'JOIN' not in b:
            q = s.recv(999)
            if not q: return
            b += q
        m = ':x!x@x PRIVMSG #canal :olá 🎮\r\n'.encode(); s.sendall(m[:28]); time.sleep(.05); s.sendall(m[28:]); time.sleep(.3)
    except OSError: pass
    finally: s.close()
def chat():
    while True: threading.Thread(target=irc, args=(i.accept()[0],), daemon=True).start()
for f in (a.serve_forever, b.serve_forever, chat): threading.Thread(target=f, daemon=True).start()
open(d + '/portas', 'w').write(f'{a.server_port} {b.server_port} {i.getsockname()[1]}\n')
time.sleep(120)
