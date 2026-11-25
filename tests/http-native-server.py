import http.server,sys,time,pathlib
class Handler(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path in ('/slow','/test-slow'):
            pathlib.Path(sys.argv[1],self.path[1:]+"-started").touch()
            time.sleep(12)
        body=b'{"value":"verified data"}'
        status=200
        if self.path=='/snapshot':
            body=b'{"value":{"level":0.25,"enabled":true,"label":"123"},"private":"not selected"}'
        elif self.path=='/snapshot-next':
            body=b'{"value":42,"private":"not selected"}'
        elif self.path=='/snapshot-kv':
            body=b'level=0.25\nenabled=true\n'
        elif self.path=='/snapshot-error':
            status=503
        elif self.path=='/snapshot-big':
            body=b'{"value":"'+b'x'*(300*1024)+b'"}'
        if self.path.startswith('/snapshot'):
            with pathlib.Path(sys.argv[1],"snapshot-requests").open("a") as f: f.write(self.path+"\n")
        try:
            self.send_response(status);self.send_header("Content-Type","application/json");self.end_headers();self.wfile.write(body)
        except (BrokenPipeError,ConnectionResetError):pass
server=http.server.ThreadingHTTPServer(('127.0.0.1',0),Handler)
pathlib.Path(sys.argv[1],"port").write_text(str(server.server_port))
server.serve_forever()
