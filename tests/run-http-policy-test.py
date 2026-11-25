"""Exercise the same production libcurl policy against disposable loopback servers."""
import http.server
import os
import pathlib
import shlex
import ssl
import subprocess
import tempfile
import threading
import time
class Handler(http.server.BaseHTTPRequestHandler):
    def log_message(self,*args): pass
    def do_GET(self):
        if self.path == '/slow': time.sleep(3)
        body = b'x'*2048 if self.path=='/large' else b'ok'
        try:
            self.send_response(200); self.end_headers(); self.wfile.write(body)
        except (BrokenPipeError, ConnectionResetError): pass
with tempfile.TemporaryDirectory() as tmp:
    p=pathlib.Path(tmp)
    subprocess.run(['openssl','req','-x509','-newkey','rsa:2048','-nodes','-days','1','-subj','/CN=localhost','-keyout',str(p/'key.pem'),'-out',str(p/'cert.pem')],check=True,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
    plain=http.server.ThreadingHTTPServer(('127.0.0.1',0),Handler)
    https=http.server.ThreadingHTTPServer(('127.0.0.1',0),Handler)
    ctx=ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    ctx.load_cert_chain(p/'cert.pem',p/'key.pem')
    https.socket=ctx.wrap_socket(https.socket,server_side=True)
    for server in (plain,https): threading.Thread(target=server.serve_forever,daemon=True).start()
    root=pathlib.Path(__file__).resolve().parents[1]
    flags=shlex.split(subprocess.check_output(['pkg-config','--cflags','--libs','libcurl'],text=True))
    subprocess.run(['c++','-std=c++17','-I',str(root/'src'),str(root/'tests/http-policy-test.cpp'),'-o',str(p/'test'),*flags],check=True)
    env=dict(os.environ,NO_PROXY='*',no_proxy='*')
    subprocess.run([str(p/'test'),f'http://127.0.0.1:{plain.server_port}',f'https://localhost:{https.server_port}'],check=True,env=env,timeout=15)
    plain.shutdown();https.shutdown()
