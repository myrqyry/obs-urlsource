import http.server,sys,time,pathlib
class Handler(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path in ('/slow','/test-slow'):
            pathlib.Path(sys.argv[1],self.path[1:]+"-started").touch()
            time.sleep(12)
        body=b'{"value":"verified data"}'
        try:
            self.send_response(200);self.send_header("Content-Type","application/json");self.end_headers();self.wfile.write(body)
        except (BrokenPipeError,ConnectionResetError):pass
server=http.server.ThreadingHTTPServer(('127.0.0.1',0),Handler)
pathlib.Path(sys.argv[1],"port").write_text(str(server.server_port))
server.serve_forever()
